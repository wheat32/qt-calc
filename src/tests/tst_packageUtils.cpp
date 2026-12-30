#include <QtTest/QtTest>

#include "platform/packageUtils.h"

class TstPackageUtils : public QObject
{
    Q_OBJECT

private slots:
    void cleanup()
    {
        qunsetenv("FLATPAK_ID");
        qunsetenv("APPIMAGE");
    }

    void packageType_noVariables_isNative()
    {
        cleanup();
        QCOMPARE(packageType(), PackageType::Native);
    }

    void packageType_appImageVariable_isAppImage()
    {
        qputenv("APPIMAGE", "/home/user/.local/bin/qt-calc");
        QCOMPARE(packageType(), PackageType::AppImage);
        QCOMPARE(appImagePath(), QStringLiteral("/home/user/.local/bin/qt-calc"));
    }

    void packageType_flatpakVariable_isFlatpak()
    {
        qputenv("FLATPAK_ID", "io.github.wheat32.QtCalc");
        QCOMPARE(packageType(), PackageType::Flatpak);
    }

    void appImageCommand_mounted_startsTheFile()
    {
        const auto [program, arguments] = appImageCommand(QStringLiteral("/opt/qt-calc"),
                                                          QStringLiteral("/tmp/.mount_qt-calAbCdEf"));
        QCOMPARE(program, QStringLiteral("/opt/qt-calc"));
        QCOMPARE(arguments, QStringList());
    }

    void appImageCommand_unpackedByAppImageRun_startsAppImageRun()
    {
        const auto [program, arguments] = appImageCommand(QStringLiteral("/opt/qt-calc"),
                                                          QStringLiteral("/home/user/.cache/appimage-run/0a1b2c"));
        QCOMPARE(program, QStringLiteral("appimage-run"));
        QCOMPARE(arguments, QStringList{QStringLiteral("/opt/qt-calc")});
    }
};

QTEST_MAIN(TstPackageUtils)
#include "tst_packageUtils.moc"
