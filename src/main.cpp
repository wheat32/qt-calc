#include <QApplication>
#include <QIcon>
#include <QLocale>
#include <QLoggingCategory>
#include <QScreen>
#include <QStandardPaths>
#include <QStyleFactory>
#include <QSysInfo>

#include "appConfig.h"
#include "appVersion.h"
#include "debug.h"
#include "localization.h"
#include "mainWindow.h"
#include "platform/desktopAppearance.h"
#include "platform/packageUtils.h"
#include "themeManager.h"

namespace
{
const QString APP_ID = QStringLiteral("io.github.wheat32.QtCalc");

constexpr int LOG_LABEL_WIDTH = 17;
constexpr double PERCENT      = 100.0;

// The start menu entry through which the desktop knows the app, empty if it
// is not installed. The one inside of an AppImage is not seen by the desktop.
QString startMenuEntry()
{
    const QString appDir = qEnvironmentVariable("APPDIR");
    const QStringList found = QStandardPaths::locateAll(QStandardPaths::ApplicationsLocation,
                                                        APP_ID + QStringLiteral(".desktop"));
    for (const QString& path : found)
    {
        if (appDir.isEmpty() == true || path.startsWith(appDir) == false)
        {
            return path;
        }
    }
    return QString();
}

// Turns off what Qt prints about things that are as they should be. The
// variable QT_LOGGING_RULES still turns it on again.
void quietQt()
{
    // The language list has names in many scripts. Qt says so for each one
    // that the desktop's font lacks, and then takes a font that has it.
    QStringList rules{QStringLiteral("qt.text.font.db.info=false")};
    if (startMenuEntry().isEmpty() == true)
    {
        // Qt introduces the app to the desktop portal, which only takes
        // installed ones. Nothing here needs that; logStart() tells it.
        rules.append(QStringLiteral("qt.qpa.services.warning=false"));
    }
    QLoggingCategory::setFilterRules(rules.join(QLatin1Char('\n')));
}

QString windowSystem()
{
    const QString platform = QGuiApplication::platformName();
    if (platform.startsWith(QLatin1String("wayland")) == true)
    {
        return QStringLiteral("Wayland");
    }
    if (platform != QLatin1String("xcb"))
    {
        return platform;
    }
    return qEnvironmentVariableIsSet("WAYLAND_DISPLAY") == true ? QStringLiteral("X11, through XWayland")
                                                                : QStringLiteral("X11");
}

QString screenText()
{
    const QScreen* screen = QGuiApplication::primaryScreen();
    if (screen == nullptr)
    {
        return QStringLiteral("none");
    }
    return QStringLiteral("%1 x %2 at %3%")
        .arg(screen->size().width())
        .arg(screen->size().height())
        .arg(qRound(screen->devicePixelRatio() * PERCENT));
}

void logLine(const QString& label, const QString& value)
{
    DBG_APP(QStringLiteral("%1: %2").arg(label.leftJustified(LOG_LABEL_WIDTH), value));
}

// What a bug report needs to say about the system.
void logStart()
{
    const QString desktop = qEnvironmentVariable("XDG_CURRENT_DESKTOP");
    const QString entry = startMenuEntry();
    DBG_APP(QStringLiteral("=== Calculator starting ==="));
    logLine(QStringLiteral("App version"), QCoreApplication::applicationVersion());
    logLine(QStringLiteral("Qt version"), QString::fromLatin1(qVersion()));
    logLine(QStringLiteral("Package type"), packageTypeName());
    logLine(QStringLiteral("Program"), packageType() == PackageType::AppImage
                                           ? appImagePath() : QCoreApplication::applicationFilePath());
    logLine(QStringLiteral("Start menu entry"), entry.isEmpty() == true ? QStringLiteral("none") : entry);
    logLine(QStringLiteral("OS"), QSysInfo::prettyProductName());
    logLine(QStringLiteral("Kernel"), QSysInfo::kernelVersion());
    logLine(QStringLiteral("CPU arch"), QSysInfo::currentCpuArchitecture());
    logLine(QStringLiteral("Desktop"), desktop.isEmpty() == true ? QStringLiteral("unknown") : desktop);
    logLine(QStringLiteral("Window system"), windowSystem());
    logLine(QStringLiteral("Screen"), screenText());
    logLine(QStringLiteral("Font"), QApplication::font().family());
    logLine(QStringLiteral("Locale"), QLocale::system().name());
    logLine(QStringLiteral("Config dir"), AppConfig::configDir());
    DBG_APP(QStringLiteral("==========================="));
}
} // namespace

int main(int argc, char* argv[])
{
    quietQt();
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("QtCalc"));
    QCoreApplication::setApplicationVersion(AppVersion::embedded().fullVersion());
    QGuiApplication::setDesktopFileName(APP_ID);
    // The same look everywhere: the desktop's own style would fight the
    // app's colors.
    QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

    logStart();
    AppConfig::instance().logLoadedConfig();
    Localization::instance().start();
    QApplication::setWindowIcon(QIcon::fromTheme(APP_ID, QIcon(QStringLiteral(":/assets/app.svg"))));

    DesktopAppearance::instance().start();
    ThemeManager::instance().start();

    MainWindow window;
    window.show();
    return QApplication::exec();
}
