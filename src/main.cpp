#include <QApplication>
#include <QIcon>
#include <QStyleFactory>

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
} // namespace

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("QtCalc"));
    QCoreApplication::setApplicationVersion(AppVersion::embedded().fullVersion());
    QGuiApplication::setDesktopFileName(APP_ID);
    // The same look everywhere: the desktop's own style would fight the
    // app's colors.
    QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

    Localization::instance().start();
    QApplication::setWindowIcon(QIcon::fromTheme(APP_ID, QIcon(QStringLiteral(":/assets/app.svg"))));
    DBG_APP(QStringLiteral("Calculator %1 (%2), Qt %3")
                .arg(QCoreApplication::applicationVersion(), packageTypeName(), QString::fromLatin1(qVersion())));

    DesktopAppearance::instance().start();
    ThemeManager::instance().start();

    MainWindow window;
    window.show();
    return QApplication::exec();
}
