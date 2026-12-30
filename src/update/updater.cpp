#include "updater.h"

#include <QCoreApplication>
#include <QJsonDocument>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QProcessEnvironment>
#include <QSysInfo>

#include "../appVersion.h"
#include "../debug.h"
#include "../platform/packageUtils.h"
#include "appImageReplacer.h"

namespace
{
const QString RELEASES_API_URL  = QStringLiteral(UPDATE_FEED_URL); // set by CMakeLists.txt
const QString RELEASES_PAGE_URL = QStringLiteral("https://github.com/wheat32/qt-calc/releases");
// GitHub turns away requests without one.
const QString USER_AGENT = QStringLiteral("qt-calc");

constexpr int CHECK_TIMEOUT_MS = 15000;
// Without any data for this long; a slow download may take its time.
constexpr int DOWNLOAD_TIMEOUT_MS = 30000;

QNetworkRequest requestFor(const QString& url, const int timeout)
{
    QNetworkRequest request{QUrl(url)};
    request.setHeader(QNetworkRequest::UserAgentHeader, USER_AGENT);
    request.setTransferTimeout(timeout);
    return request;
}
} // namespace

Updater& Updater::instance()
{
    static Updater updater;
    return updater;
}

bool Updater::canInstall() const
{
    // The checksum is what makes sure that the download is the release's.
    return packageType() == PackageType::AppImage && m_asset.sha256.isEmpty() == false
        && AppImageReplacer::canReplace(appImagePath()) == true;
}

void Updater::setState(const State state)
{
    m_state = state;
    emit changed();
}

void Updater::fail(const QString& error)
{
    DBG_UPDATE(QStringLiteral("The update failed: ") + error);
    m_error = error;
    setState(State::UpdateFailed);
}

void Updater::check()
{
    if (m_state == State::Checking || m_state == State::Downloading || m_state == State::Ready) return;
    DBG_UPDATE(QStringLiteral("Checking for updates..."));
    setState(State::Checking);
    QNetworkRequest request = requestFor(RELEASES_API_URL, CHECK_TIMEOUT_MS);
    request.setRawHeader("Accept", "application/vnd.github+json");
    QNetworkReply* reply = m_network.get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() { onChecked(reply); });
}

void Updater::onChecked(QNetworkReply* reply)
{
    reply->deleteLater();
    if (reply->error() != QNetworkReply::NoError)
    {
        DBG_UPDATE(QStringLiteral("Could not check for updates: ") + reply->errorString());
        setState(State::CheckFailed);
        return;
    }
    const QJsonDocument document = QJsonDocument::fromJson(reply->readAll());
    if (document.isArray() == false)
    {
        DBG_UPDATE(QStringLiteral("The list of releases could not be read"));
        setState(State::CheckFailed);
        return;
    }
    const std::optional<ReleaseFeed::NewRelease> found = ReleaseFeed::findNewerRelease(
        AppVersion::embedded().fullVersion(), document.array(), RELEASES_PAGE_URL);
    if (found.has_value() == false)
    {
        DBG_UPDATE(QStringLiteral("Up to date, nothing is newer than ") + AppVersion::embedded().fullVersion());
        setState(State::UpToDate);
        return;
    }
    m_release = *found;
    m_asset = ReleaseFeed::findAppImage(m_release.assets, QSysInfo::currentCpuArchitecture())
        .value_or(ReleaseFeed::Asset());
    DBG_UPDATE(QStringLiteral("Version %1 is available").arg(m_release.version));
    setState(State::Available);
}

void Updater::update()
{
    if (m_state != State::Available && m_state != State::UpdateFailed) return;
    if (canInstall() == false) return;
    m_file.setFileName(AppImageReplacer::downloadPath(appImagePath()));
    if (m_file.open(QIODevice::WriteOnly | QIODevice::Truncate) == false)
    {
        fail(tr("The folder of the AppImage cannot be written to."));
        return;
    }
    m_progress = 0.0;
    DBG_UPDATE(QStringLiteral("Downloading ") + m_asset.url);
    m_download = m_network.get(requestFor(m_asset.url, DOWNLOAD_TIMEOUT_MS));
    connect(m_download, &QNetworkReply::readyRead, this, &Updater::writeDownload);
    connect(m_download, &QNetworkReply::downloadProgress, this, [this](const qint64 received, const qint64 total)
    {
        const qint64 size = total > 0 ? total : m_asset.size;
        m_progress = size > 0 ? qMin(1.0, static_cast<double>(received) / static_cast<double>(size)) : 0.0;
        emit changed();
    });
    connect(m_download, &QNetworkReply::finished, this, &Updater::onDownloaded);
    setState(State::Downloading);
}

void Updater::writeDownload()
{
    if (m_file.isOpen() == false) return;
    const QByteArray data = m_download->readAll();
    if (m_file.write(data) == data.size()) return;
    // Closed first: aborting reports the download as finished.
    m_file.close();
    m_download->abort();
}

void Updater::cancel()
{
    if (m_state != State::Downloading) return;
    setState(State::Available);
    m_download->abort();
}

void Updater::onDownloaded()
{
    QNetworkReply* reply = m_download;
    reply->deleteLater();
    if (reply->error() == QNetworkReply::NoError)
    {
        writeDownload();
    }
    const bool written = m_file.isOpen() == true && m_file.flush() == true;
    m_file.close();
    if (m_state != State::Downloading) // canceled
    {
        m_file.remove();
        return;
    }
    if (reply->error() != QNetworkReply::NoError && reply->error() != QNetworkReply::OperationCanceledError)
    {
        DBG_UPDATE(reply->errorString());
        m_file.remove();
        fail(tr("The download was interrupted. Check your internet connection."));
        return;
    }
    if (written == false)
    {
        m_file.remove();
        fail(tr("The download could not be saved. The disk may be full."));
        return;
    }

    const std::optional<AppImageReplacer::Error> error = AppImageReplacer::replace(appImagePath(), m_asset.sha256);
    if (error.has_value() == false)
    {
        DBG_UPDATE(QStringLiteral("Installed version ") + m_release.version);
        setState(State::Ready);
        return;
    }
    switch (*error)
    {
        case AppImageReplacer::Error::NotWritable:
            fail(tr("The AppImage cannot be replaced. You may not have the permission to change it."));
            break;

        case AppImageReplacer::Error::Corrupt:
            fail(tr("The download is damaged and was not installed."));
            break;

        case AppImageReplacer::Error::Failed:
            fail(tr("The new version could not be put in place."));
            break;
    }
}

void Updater::restart()
{
    // Not this version's environment, which points into its own mount.
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    const QString mount = environment.value(QStringLiteral("APPDIR"));
    for (const QString& name : environment.keys())
    {
        const bool isRuntimes = name == QLatin1String("APPIMAGE") || name == QLatin1String("ARGV0")
            || name == QLatin1String("OWD");
        if (isRuntimes == true || (mount.isEmpty() == false && environment.value(name).contains(mount) == true))
        {
            environment.remove(name);
        }
    }
    const auto [program, arguments] = appImageCommand(appImagePath(), mount);
    QProcess process;
    process.setProgram(program);
    process.setArguments(arguments);
    process.setProcessEnvironment(environment);
    if (process.startDetached() == false)
    {
        DBG_UPDATE(QStringLiteral("The new version could not be started"));
        return;
    }
    QCoreApplication::quit();
}
