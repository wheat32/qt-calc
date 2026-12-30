#pragma once

// keepOnTop.h
// Keeps the window above all others, where the desktop lets an app do that.

class QWidget;

namespace KeepOnTop
{
// On X11 always. Wayland has no way to ask for it, but KDE's window manager
// can be told through its scripting interface; elsewhere there is none.
[[nodiscard]] bool isSupported();

void set(const QWidget* window, bool onTop);
} // namespace KeepOnTop
