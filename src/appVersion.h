#pragma once

// appVersion.h
// The contents of version.json, the single source of truth for the app's
// version. Every reader goes through here instead of parsing the embedded file
// itself.

#include <QByteArray>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>

namespace AppVersion
{
struct Info
{
    QString appVersion;        // "1.2.0"; empty when the file could not be read
    QString prereleaseVersion; // "beta.1"; empty for a normal release

    // Whether this build is a pre-release.
    [[nodiscard]] bool isPrerelease() const
    {
        return prereleaseVersion.isEmpty() == false;
    }

    // "1.2.0" for a normal release, "1.2.0-beta.1" for a pre-release. Empty
    // when the app version is unknown. The version shown, released and
    // compared everywhere; appVersion alone does not tell a pre-release from
    // its release.
    [[nodiscard]] QString fullVersion() const
    {
        if (appVersion.isEmpty() == true || isPrerelease() == false)
        {
            return appVersion;
        }
        return appVersion + QLatin1Char('-') + prereleaseVersion;
    }
};

// Reads the fields out of version.json's contents. A missing key leaves its
// field empty; an empty or missing `prerelease_version` is a normal release.
inline Info parse(const QByteArray& json)
{
    const QJsonObject root = QJsonDocument::fromJson(json).object();
    Info info;
    info.appVersion        = root.value(QStringLiteral("app_version")).toString().trimmed();
    info.prereleaseVersion = root.value(QStringLiteral("prerelease_version")).toString().trimmed();
    return info;
}

// The embedded :/version.json, read once.
inline const Info& embedded()
{
    static const Info info = []()
    {
        QFile file(QStringLiteral(":/version.json"));
        if (file.open(QIODevice::ReadOnly) == false)
        {
            return Info();
        }
        return parse(file.readAll());
    }();
    return info;
}
} // namespace AppVersion
