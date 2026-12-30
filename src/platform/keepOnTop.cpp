#include "keepOnTop.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusReply>
#include <QGuiApplication>
#include <QTemporaryFile>
#include <QWidget>
#include <QWindow>

#include "../debug.h"
#include "packageUtils.h"

namespace
{
const QString KWIN_SERVICE     = QStringLiteral("org.kde.KWin");
const QString SCRIPTING_PATH   = QStringLiteral("/Scripting");
const QString SCRIPTING        = QStringLiteral("org.kde.kwin.Scripting");
const QString SCRIPT_INTERFACE = QStringLiteral("org.kde.kwin.Script");
const QString SCRIPT_NAME      = QStringLiteral("qt-calc-keep-on-top");

// KWin runs this and forgets it again. windowList() is Plasma 6's name for
// Plasma 5's clientList().
const QString SCRIPT = QStringLiteral(
    "const windows = workspace.windowList ? workspace.windowList() : workspace.clientList();\n"
    "for (const window of windows) {\n"
    "    if (window.pid === %1 && window.normalWindow) {\n"
    "        window.keepAbove = %2;\n"
    "    }\n"
    "}\n");

bool isX11()
{
    return QGuiApplication::platformName() == QLatin1String("xcb");
}

void runKWinScript(const QString& code)
{
    QTemporaryFile file;
    if (file.open() == false) return;
    file.write(code.toUtf8());
    file.flush();

    QDBusInterface scripting(KWIN_SERVICE, SCRIPTING_PATH, SCRIPTING);
    scripting.call(QStringLiteral("unloadScript"), SCRIPT_NAME);
    const QDBusReply<int> id = scripting.call(QStringLiteral("loadScript"), file.fileName(), SCRIPT_NAME);
    if (id.isValid() == false || id.value() < 0)
    {
        DBG_APP(QStringLiteral("KWin did not load the keep-on-top script: ") + id.error().message());
        return;
    }
    QDBusInterface script(KWIN_SERVICE, QStringLiteral("/Scripting/Script%1").arg(id.value()), SCRIPT_INTERFACE);
    script.call(QStringLiteral("run"));
    scripting.call(QStringLiteral("unloadScript"), SCRIPT_NAME);
}
} // namespace

namespace KeepOnTop
{
bool isSupported()
{
    if (isX11() == true) return true;
    // The sandbox may neither talk to KWin nor does it know the app's real
    // process ID.
    if (packageType() == PackageType::Flatpak) return false;
    const QDBusConnection bus = QDBusConnection::sessionBus();
    return QGuiApplication::platformName().startsWith(QLatin1String("wayland")) == true && bus.isConnected() == true
        && bus.interface()->isServiceRegistered(KWIN_SERVICE).value() == true;
}

void set(const QWidget* window, const bool onTop)
{
    if (isX11() == true)
    {
        // On the QWindow: the widget's own flag would hide the window first.
        QWindow* handle = window->windowHandle();
        if (handle != nullptr)
        {
            handle->setFlag(Qt::WindowStaysOnTopHint, onTop);
        }
        return;
    }
    runKWinScript(SCRIPT.arg(QString::number(QCoreApplication::applicationPid()),
                             onTop == true ? QStringLiteral("true") : QStringLiteral("false")));
}
} // namespace KeepOnTop
