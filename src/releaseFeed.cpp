#include "releaseFeed.h"

#include "releaseVersion.h"

#include <QJsonObject>

namespace
{
const QString SHA256_PREFIX = QStringLiteral("sha256:");

QList<ReleaseFeed::Asset> readAssets(const QJsonArray& array)
{
    QList<ReleaseFeed::Asset> assets;
    for (const QJsonValue& value : array)
    {
        const QJsonObject object = value.toObject();
        ReleaseFeed::Asset asset;
        asset.name = object.value(QStringLiteral("name")).toString();
        asset.url = object.value(QStringLiteral("browser_download_url")).toString();
        asset.size = object.value(QStringLiteral("size")).toInteger();
        const QString digest = object.value(QStringLiteral("digest")).toString();
        if (digest.startsWith(SHA256_PREFIX) == true)
        {
            asset.sha256 = digest.sliced(SHA256_PREFIX.size()).toLower();
        }
        if (asset.name.isEmpty() == true || asset.url.isEmpty() == true) continue;
        assets.append(asset);
    }
    return assets;
}
} // namespace

namespace ReleaseFeed
{
std::optional<NewRelease> findNewerRelease(const QString& currentVersion, const QJsonArray& releases,
                                           const QString& fallbackUrl)
{
    const std::optional<ReleaseVersion> current = ReleaseVersion::parse(currentVersion);
    if (current.has_value() == false) return std::nullopt;

    const bool includePrereleases = current->isPrerelease();
    std::optional<ReleaseVersion> newestVersion;
    std::optional<NewRelease> newest;

    for (const QJsonValue& value : releases)
    {
        if (value.isObject() == false) continue;
        const QJsonObject release = value.toObject();
        if (release.value(QStringLiteral("draft")).toBool(false) == true) continue;

        const bool isPrerelease = release.value(QStringLiteral("prerelease")).toBool(false);
        if (isPrerelease == true && includePrereleases == false) continue;

        const QString tag = release.value(QStringLiteral("tag_name")).toString();
        const std::optional<ReleaseVersion> version = ReleaseVersion::parse(tag);
        if (version.has_value() == false) continue;
        if (*version <= *current) continue;
        if (newestVersion.has_value() == true && *version <= *newestVersion) continue;

        NewRelease found;
        found.version = tag.startsWith(QLatin1Char('v')) == true ? tag.mid(1) : tag;
        found.url = release.value(QStringLiteral("html_url")).toString(fallbackUrl);
        if (found.url.isEmpty() == true)
        {
            found.url = fallbackUrl;
        }
        found.isPrerelease = isPrerelease;
        found.assets = readAssets(release.value(QStringLiteral("assets")).toArray());
        newestVersion = version;
        newest = found;
    }
    return newest;
}

std::optional<Asset> findAppImage(const QList<Asset>& assets, const QString& cpuArchitecture)
{
    // QSysInfo says "arm64" where the file names use the kernel's name.
    const QString architecture = cpuArchitecture == QLatin1String("arm64") ? QStringLiteral("aarch64")
                                                                           : cpuArchitecture;
    const QString ending = QStringLiteral("-%1.AppImage").arg(architecture);
    for (const Asset& asset : assets)
    {
        if (asset.name.endsWith(ending) == true)
        {
            return asset;
        }
    }
    return std::nullopt;
}
} // namespace ReleaseFeed
