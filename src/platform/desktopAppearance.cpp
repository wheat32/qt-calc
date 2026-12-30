#include "desktopAppearance.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QEventLoop>
#include <QFile>
#include <QMap>
#include <QProcess>
#include <QStandardPaths>
#include <QTimer>
#include <QVariantMap>

#include "../debug.h"
#include "appearanceParsing.h"
#include "packageUtils.h"

using PortalSettings = QMap<QString, QVariantMap>;
Q_DECLARE_METATYPE(PortalSettings)

namespace
{
const QString PORTAL_SERVICE       = QStringLiteral("org.freedesktop.portal.Desktop");
const QString PORTAL_PATH          = QStringLiteral("/org/freedesktop/portal/desktop");
const QString SETTINGS_INTERFACE   = QStringLiteral("org.freedesktop.portal.Settings");
const QString APPEARANCE_NAMESPACE = QStringLiteral("org.freedesktop.appearance");
const QString ACCENT_KEY           = QStringLiteral("accent-color");
const QString COLOR_SCHEME_KEY     = QStringLiteral("color-scheme");

// Generous: the first portal call of a session can start the portal.
constexpr int PORTAL_TIMEOUT_MS = 5000;
// How long the first window waits for the answer. A running portal takes a
// few milliseconds.
constexpr int STARTUP_WAIT_MS = 400;
constexpr int GSETTINGS_TIMEOUT_MS = 1000;

// Portal values arrive wrapped in one or two D-Bus variants.
QVariant unwrap(QVariant value)
{
    while (value.metaType() == QMetaType::fromType<QDBusVariant>())
    {
        value = qvariant_cast<QDBusVariant>(value).variant();
    }
    return value;
}

bool desktopIs(const QString& name)
{
    return qEnvironmentVariable("XDG_CURRENT_DESKTOP").split(QLatin1Char(':')).contains(name, Qt::CaseInsensitive);
}

QString describe(const std::optional<QColor>& accent)
{
    return accent.has_value() == true ? accent->name() : QStringLiteral("none");
}
} // namespace

DesktopAppearance& DesktopAppearance::instance()
{
    static DesktopAppearance appearance;
    return appearance;
}

void DesktopAppearance::start()
{
    qDBusRegisterMetaType<PortalSettings>();
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (bus.isConnected() == false)
    {
        readDesktopSettings();
        DBG_THEME(QStringLiteral("Accent color, without a D-Bus session: ") + describe(m_accent));
        return;
    }

    bus.connect(PORTAL_SERVICE, PORTAL_PATH, SETTINGS_INTERFACE, QStringLiteral("SettingChanged"), this,
                SLOT(onPortalSettingChanged(QString, QString, QDBusVariant)));

    QDBusMessage message = QDBusMessage::createMethodCall(PORTAL_SERVICE, PORTAL_PATH, SETTINGS_INTERFACE,
                                                          QStringLiteral("ReadAll"));
    message << QStringList{APPEARANCE_NAMESPACE};
    QDBusPendingCallWatcher* watcher = new QDBusPendingCallWatcher(bus.asyncCall(message, PORTAL_TIMEOUT_MS), this);

    QEventLoop loop;
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher* finished)
    {
        finished->deleteLater();
        const QDBusPendingReply<PortalSettings> reply = *finished;
        if (reply.isValid() == true)
        {
            const QVariantMap settings = reply.value().value(APPEARANCE_NAMESPACE);
            for (auto it = settings.constBegin(); it != settings.constEnd(); ++it)
            {
                applyPortalValue(it.key(), it.value());
            }
        }
        if (m_accent.has_value() == false)
        {
            readDesktopSettings();
        }
        DBG_THEME(QStringLiteral("Accent color: ") + describe(m_accent));
        emit changed();
    });
    connect(watcher, &QDBusPendingCallWatcher::finished, &loop, &QEventLoop::quit);
    QTimer::singleShot(STARTUP_WAIT_MS, &loop, &QEventLoop::quit);
    loop.exec(QEventLoop::ExcludeUserInputEvents);
}

void DesktopAppearance::applyPortalValue(const QString& key, const QVariant& value)
{
    const QVariant plain = unwrap(value);
    if (key == COLOR_SCHEME_KEY)
    {
        m_dark = AppearanceParsing::darkFromPortal(plain.toUInt());
        return;
    }
    if (key != ACCENT_KEY || plain.metaType() != QMetaType::fromType<QDBusArgument>()) return;
    const QDBusArgument argument = plain.value<QDBusArgument>();
    if (argument.currentSignature() != QLatin1String("(ddd)")) return;
    double red = 0.0;
    double green = 0.0;
    double blue = 0.0;
    argument.beginStructure();
    argument >> red >> green >> blue;
    argument.endStructure();
    m_accent = AppearanceParsing::accentFromPortal(red, green, blue);
}

void DesktopAppearance::onPortalSettingChanged(const QString& ns, const QString& key, const QDBusVariant& value)
{
    if (ns != APPEARANCE_NAMESPACE || (key != ACCENT_KEY && key != COLOR_SCHEME_KEY)) return;
    applyPortalValue(key, value.variant());
    DBG_THEME(QStringLiteral("The desktop changed %1, accent color: %2").arg(key, describe(m_accent)));
    emit changed();
}

void DesktopAppearance::readDesktopSettings()
{
    // Inside the sandbox the desktop's own settings are out of reach.
    if (packageType() == PackageType::Flatpak) return;

    if (desktopIs(QStringLiteral("KDE")) == true)
    {
        QFile file(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
                   + QStringLiteral("/kdeglobals"));
        if (file.open(QIODevice::ReadOnly) == true)
        {
            m_accent = AppearanceParsing::accentFromKdeGlobals(QString::fromUtf8(file.readAll()));
        }
        return;
    }

    if (desktopIs(QStringLiteral("GNOME")) == true)
    {
        QProcess process;
        process.start(QStringLiteral("gsettings"), {QStringLiteral("get"),
                                                    QStringLiteral("org.gnome.desktop.interface"), ACCENT_KEY});
        if (process.waitForFinished(GSETTINGS_TIMEOUT_MS) == true && process.exitCode() == 0)
        {
            m_accent = AppearanceParsing::accentFromGsettings(QString::fromUtf8(process.readAllStandardOutput()));
        }
    }
}
