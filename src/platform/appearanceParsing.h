#pragma once

// appearanceParsing.h
// Reads the accent color and the light or dark preference out of what the
// different desktops answer with. Asking them is desktopAppearance.h's job.

#include <QColor>
#include <QString>

#include <optional>

namespace AppearanceParsing
{
// org.freedesktop.appearance accent-color: red, green and blue from 0 to 1.
// Anything outside of that means no accent color is set.
[[nodiscard]] std::optional<QColor> accentFromPortal(double red, double green, double blue);

// org.freedesktop.appearance color-scheme: 1 prefers dark, 2 light, and 0
// neither. Whether it is dark.
[[nodiscard]] std::optional<bool> darkFromPortal(uint value);

// Contents of KDE's kdeglobals: the accent color the user chose, or else the
// one of the color scheme.
[[nodiscard]] std::optional<QColor> accentFromKdeGlobals(const QString& contents);

// Output of `gsettings get org.gnome.desktop.interface accent-color`: the
// name of one of GNOME's accent colors, 'blue' or 'teal'.
[[nodiscard]] std::optional<QColor> accentFromGsettings(const QString& output);

// Black or white, whichever is easier to read on `background`.
[[nodiscard]] QColor textColorOn(const QColor& background);
} // namespace AppearanceParsing
