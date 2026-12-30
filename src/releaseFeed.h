#pragma once

// releaseFeed.h
// Picks the release worth telling the user about out of GitHub's list of
// releases. Someone on a normal release is only told about newer normal
// releases. Someone on a pre-release (1.16.0-beta.1) is told about anything
// newer, pre-releases included, so they also hear of the release it leads
// to. Drafts never count.

#include <QJsonArray>
#include <QList>
#include <QString>

#include <optional>

namespace ReleaseFeed
{
// One of the files attached to a release.
struct Asset
{
    QString name;   // "qt-calc-x86_64.AppImage"
    QString url;    // where to download it
    qint64 size = 0;
    QString sha256; // in hexadecimal; empty when GitHub does not say
};

struct NewRelease
{
    QString version; // "1.16.0" or "1.16.0-beta.1"
    QString url;     // the release's page on GitHub
    bool isPrerelease = false;
    QList<Asset> assets;
};

// The newest release in `releases` (GitHub's releases API response: objects
// with tag_name, prerelease, draft and html_url) that is newer than
// `currentVersion`. `fallbackUrl` is used for a release without an html_url.
std::optional<NewRelease> findNewerRelease(const QString& currentVersion, const QJsonArray& releases,
                                           const QString& fallbackUrl);

// The AppImage in `assets` for a CPU, as QSysInfo::currentCpuArchitecture()
// names it. Nothing when there is none.
std::optional<Asset> findAppImage(const QList<Asset>& assets, const QString& cpuArchitecture);
} // namespace ReleaseFeed
