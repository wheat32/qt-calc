#pragma once

// modeInfo.h
// The names and icons the modes are shown with.

#include <QString>

#include "appMode.h"

namespace ModeInfo
{
[[nodiscard]] QString title(const AppMode& mode);
// The name of an icon in :/assets.
[[nodiscard]] QString icon(const AppMode& mode);
} // namespace ModeInfo
