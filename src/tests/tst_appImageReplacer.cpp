#include <QtTest/QtTest>

#include <QCryptographicHash>
#include <QTemporaryDir>

#include "update/appImageReplacer.h"

namespace
{
const QByteArray HEADER = QByteArrayLiteral("\x7f" "ELF\x02\x01\x01\x00" "AI\x02");

void writeFile(const QString& path, const QByteArray& contents)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(contents);
}

QByteArray readFile(const QString& path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) == true ? file.readAll() : QByteArray();
}

QString sha256(const QByteArray& contents)
{
    return QString::fromLatin1(QCryptographicHash::hash(contents, QCryptographicHash::Sha256).toHex());
}
} // namespace

class TstAppImageReplacer : public QObject
{
    Q_OBJECT

private slots:
    void init()
    {
        m_dir = std::make_unique<QTemporaryDir>();
        m_path = m_dir->filePath(QStringLiteral("qt-calc"));
        writeFile(m_path, HEADER + "old");
        QFile::setPermissions(m_path, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner | QFile::ReadGroup);
    }

    void replace_goodDownload_takesItsPlace()
    {
        const QByteArray contents = HEADER + "new";
        writeFile(AppImageReplacer::downloadPath(m_path), contents);
        QVERIFY(AppImageReplacer::canReplace(m_path));
        QVERIFY(AppImageReplacer::replace(m_path, sha256(contents).toUpper()).has_value() == false);
        QCOMPARE(readFile(m_path), contents);
        QVERIFY(QFileInfo(m_path).isExecutable());
        QVERIFY(QFile::permissions(m_path).testFlag(QFile::ReadGroup));
        QVERIFY(QFile::exists(AppImageReplacer::downloadPath(m_path)) == false);
    }

    void replace_badDownloads_keepTheOldFile()
    {
        const QByteArray contents = HEADER + "new";
        const QByteArray notAnAppImage = "<html>Not found</html>";
        const QList<std::pair<QByteArray, QString>> downloads = {
            {contents, sha256("something else")},
            {contents, QString()}, // no checksum to compare with
            {notAnAppImage, sha256(notAnAppImage)},
            {QByteArray(), sha256(QByteArray())},
        };
        for (const auto& [download, checksum] : downloads)
        {
            writeFile(AppImageReplacer::downloadPath(m_path), download);
            QCOMPARE(AppImageReplacer::replace(m_path, checksum), std::optional(AppImageReplacer::Error::Corrupt));
            QCOMPARE(readFile(m_path), HEADER + "old");
            QVERIFY(QFile::exists(AppImageReplacer::downloadPath(m_path)) == false);
        }
    }

    void canReplace_withoutPermission_isFalse()
    {
        QVERIFY(AppImageReplacer::canReplace(m_dir->filePath(QStringLiteral("missing"))) == false);
        QFile::setPermissions(m_dir->path(), QFile::ReadOwner | QFile::ExeOwner);
        const bool writable = QFileInfo(m_dir->path()).isWritable(); // root may write anywhere
        QCOMPARE(AppImageReplacer::canReplace(m_path), writable);
        QFile::setPermissions(m_dir->path(), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    }

private:
    std::unique_ptr<QTemporaryDir> m_dir;
    QString m_path;
};

QTEST_MAIN(TstAppImageReplacer)
#include "tst_appImageReplacer.moc"
