#pragma once
// jsonFile.h
// Atomic JSON persistence shared by AppConfig and HistoryStore.
//
// QSaveFile writes to a temporary file in the same directory and renames it
// over the destination only once the content is safely on disk, so a crash or
// a full disk never leaves a half written file behind.

#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QSaveFile>
#include <QString>

#include "debug.h"

namespace JsonFile
{

// Writes `doc` to `path`, creating the parent directory if needed.
// Returns false (and logs) when the file could not be written; in that case the
// previous contents of `path` are left untouched.
inline bool write(const QString& path, const QJsonDocument& doc)
{
    const QString dirPath = QFileInfo(path).absolutePath();
    if (QDir().mkpath(dirPath) == false)
    {
        DBG_APP(QStringLiteral("Failed to create directory for ") + path);
        return false;
    }

    QSaveFile file(path);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text) == false)
    {
        DBG_APP(QStringLiteral("Failed to open %1 for writing: %2")
                    .arg(path, file.errorString()));
        return false;
    }

    file.write(doc.toJson(QJsonDocument::Indented));

    if (file.commit() == false)
    {
        DBG_APP(QStringLiteral("Failed to write %1: %2").arg(path, file.errorString()));
        return false;
    }
    return true;
}

} // namespace JsonFile
