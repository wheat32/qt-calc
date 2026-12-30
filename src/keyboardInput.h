#pragma once

#include <QKeyEvent>
#include <QLocale>

#include <optional>

// What the keys of a keyboard mean to the calculator, whatever its layout.
namespace KeyboardInput
{
// The Qt::Key that a US keyboard has for what was pressed:
// - digits of every script are Key_0 to Key_9
// - the decimal point is Key_Period. On the numpad that is the decimal key,
//   whatever it types; elsewhere the separator of the locale's thousands is
//   nothing (Key_unknown), since numbers are grouped by themselves
// - × and ÷ are Key_Asterisk and Key_Slash
// - letters of other scripts are the Latin ones in the same place
// - an accent that waits for its letter, like ^ on German keyboards, is itself
[[nodiscard]] int key(const QKeyEvent& event, const QLocale& locale = QLocale());

// The digit that key() found, or nothing.
[[nodiscard]] std::optional<int> digit(int key);

// 0 to 9 for the keys above the letters, which type symbols on some layouts,
// and for those of the numpad. Nothing for other keys.
[[nodiscard]] std::optional<int> numberKey(const QKeyEvent& event);
} // namespace KeyboardInput
