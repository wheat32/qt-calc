#pragma once

// packageUtils.h
// How this copy of the app is packaged, and what has to be done differently
// because of it.

#include <QString>
#include <QStringList>

#include <utility>

enum class PackageType { Native, AppImage, Flatpak };

// FLATPAK_ID is always set by the Flatpak runtime, and APPIMAGE by the
// AppImage's.
inline PackageType packageType()
{
    if (qEnvironmentVariableIsSet("FLATPAK_ID") == true)
    {
        return PackageType::Flatpak;
    }
    return qEnvironmentVariableIsSet("APPIMAGE") == true ? PackageType::AppImage : PackageType::Native;
}

inline QString packageTypeName()
{
    switch (packageType())
    {
        case PackageType::AppImage:
            return QStringLiteral("AppImage");

        case PackageType::Flatpak:
            return QStringLiteral("Flatpak");

        default:
            return QStringLiteral("Native");
    }
}

// Absolute path of the .AppImage file the user actually launched. Not the same
// as QCoreApplication::applicationFilePath(), which is inside the temporary
// mount and stops existing the moment the app exits.
inline QString appImagePath()
{
    return qEnvironmentVariable("APPIMAGE");
}

// The program and arguments that start the AppImage at `path`. NixOS cannot
// run AppImages itself: there they are unpacked into a cache and started by
// appimage-run, which shows in where this copy runs from (`appDir`, $APPDIR).
inline std::pair<QString, QStringList> appImageCommand(const QString& path, const QString& appDir)
{
    if (appDir.contains(QLatin1String("/appimage-run/")) == true)
    {
        return {QStringLiteral("appimage-run"), {path}};
    }
    return {path, {}};
}
