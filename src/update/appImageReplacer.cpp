#include "appImageReplacer.h"

#include <QCryptographicHash>
#include <QFile>
#include <QFileInfo>

#include <cstdio>

namespace
{
// An AppImage is an ELF executable with "AI" and its type, 2, at offset 8.
const QByteArray ELF_MAGIC = QByteArrayLiteral("\x7f" "ELF");
const QByteArray APPIMAGE_MAGIC = QByteArrayLiteral("AI\x02");
constexpr int APPIMAGE_MAGIC_OFFSET = 8;

bool isIntact(const QString& path, const QString& expectedSha256)
{
    QFile file(path);
    if (expectedSha256.isEmpty() == true || file.open(QIODevice::ReadOnly) == false) return false;
    const QByteArray header = file.peek(APPIMAGE_MAGIC_OFFSET + APPIMAGE_MAGIC.size());
    if (header.startsWith(ELF_MAGIC) == false || header.sliced(ELF_MAGIC.size()).endsWith(APPIMAGE_MAGIC) == false)
    {
        return false;
    }
    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (hash.addData(&file) == false) return false;
    return QString::fromLatin1(hash.result().toHex()) == expectedSha256.toLower();
}
} // namespace

namespace AppImageReplacer
{
QString downloadPath(const QString& appImagePath)
{
    const QFileInfo info(appImagePath);
    return QStringLiteral("%1/.%2.update").arg(info.absolutePath(), info.fileName());
}

bool canReplace(const QString& appImagePath)
{
    const QFileInfo info(appImagePath);
    return info.isFile() == true && QFileInfo(info.absolutePath()).isWritable() == true;
}

std::optional<Error> replace(const QString& appImagePath, const QString& expectedSha256)
{
    const QString newPath = downloadPath(appImagePath);
    if (canReplace(appImagePath) == false)
    {
        QFile::remove(newPath);
        return Error::NotWritable;
    }
    if (isIntact(newPath, expectedSha256) == false)
    {
        QFile::remove(newPath);
        return Error::Corrupt;
    }
    // The same permissions as before, and in any case executable.
    const QFile::Permissions permissions = QFile::permissions(appImagePath) | QFile::ReadOwner | QFile::WriteOwner
        | QFile::ExeOwner;
    // Not QFile::rename(), which refuses to replace a file.
    const bool replaced = QFile::setPermissions(newPath, permissions) == true
        && std::rename(QFile::encodeName(newPath).constData(), QFile::encodeName(appImagePath).constData()) == 0;
    if (replaced == false)
    {
        QFile::remove(newPath);
        return Error::Failed;
    }
    return std::nullopt;
}
} // namespace AppImageReplacer
