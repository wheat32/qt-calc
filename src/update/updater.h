#pragma once

#include <QFile>
#include <QNetworkAccessManager>
#include <QObject>
#include <QPointer>
#include <QString>

#include "../releaseFeed.h"

class QNetworkReply;

// ---------------------------------------------------------------------------
// Updater - looks for a newer release on GitHub and installs it. An AppImage
// updates itself: the new one is downloaded, checked and put in the old one's
// place, and used from the next start on. The other packages only learn about
// the release and open its page.
// ---------------------------------------------------------------------------
class Updater : public QObject
{
    Q_OBJECT

public:
    enum class State
    {
        Idle, // nothing asked yet
        Checking,
        UpToDate,
        CheckFailed,
        Available,
        Downloading,
        Ready, // installed, waiting for a restart
        UpdateFailed,
    };

    static Updater& instance();

    [[nodiscard]] State state() const { return m_state; }
    // The newer release, from State::Available on.
    [[nodiscard]] const ReleaseFeed::NewRelease& release() const { return m_release; }
    // How much of the download is done, from 0 to 1.
    [[nodiscard]] double progress() const { return m_progress; }
    // What went wrong, for State::UpdateFailed.
    [[nodiscard]] QString error() const { return m_error; }
    // Whether update() can install the release, or only open its page.
    [[nodiscard]] bool canInstall() const;

    void check();
    // Downloads and installs the release.
    void update();
    void cancel();
    // Starts the new version and ends this one.
    void restart();

signals:
    void changed();

private:
    Updater() = default;

    void setState(State state);
    void fail(const QString& error);
    void onChecked(QNetworkReply* reply);
    void writeDownload();
    void onDownloaded();

    QNetworkAccessManager m_network;
    State m_state = State::Idle;
    ReleaseFeed::NewRelease m_release;
    ReleaseFeed::Asset m_asset;
    QPointer<QNetworkReply> m_download;
    QFile m_file;
    double m_progress = 0.0;
    QString m_error;
};
