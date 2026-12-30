#pragma once

// appImageReplacer.h
// Swaps the AppImage file for a newer one. The new file is put next to the
// old one under a temporary name and only renamed over it once it is complete
// and its checksum is right, so there is a working AppImage at every moment.
// The app that is running keeps using the old file until it is restarted.

#include <QString>

#include <optional>

namespace AppImageReplacer
{
enum class Error
{
    NotWritable, // the AppImage's folder or file cannot be changed
    Corrupt,     // the checksum does not match, or it is not an AppImage
    Failed,      // the disk is full or the file could not be renamed
};

// Where the new version of the AppImage at `appImagePath` is downloaded to:
// in the same folder, because only there it can be renamed over the old one.
[[nodiscard]] QString downloadPath(const QString& appImagePath);

// Whether the AppImage can be replaced at all, to know before downloading.
[[nodiscard]] bool canReplace(const QString& appImagePath);

// Checks the file at downloadPath() and puts it in the AppImage's place. The
// downloaded file is gone afterwards either way. Nothing when all went well.
[[nodiscard]] std::optional<Error> replace(const QString& appImagePath, const QString& expectedSha256);
} // namespace AppImageReplacer
