#include "keyboardInput.h"

#include <array>

namespace
{
// Where a key is, as X11 and Wayland number them.
constexpr quint32 SCAN_CODE_1 = 10;
constexpr quint32 SCAN_CODE_Q = 24;
constexpr quint32 SCAN_CODE_A = 38;
constexpr quint32 SCAN_CODE_Z = 52;
constexpr int NUMBER_KEYS     = 10;

struct LetterRow
{
    quint32 firstScanCode;
    const char* letters;
};
constexpr std::array<LetterRow, 3> LETTER_ROWS = {{
    {SCAN_CODE_Q, "QWERTYUIOP"},
    {SCAN_CODE_A, "ASDFGHJKL"},
    {SCAN_CODE_Z, "ZXCVBNM"},
}};

// Latin letters end here, with those that have accents.
constexpr char16_t LAST_LATIN_LETTER = 0x024F;

std::optional<int> latinLetterAt(const quint32 scanCode)
{
    for (const LetterRow& row : LETTER_ROWS)
    {
        const QLatin1String letters(row.letters);
        if (scanCode >= row.firstScanCode && scanCode < row.firstScanCode + static_cast<quint32>(letters.size()))
        {
            return letters.at(static_cast<qsizetype>(scanCode - row.firstScanCode)).unicode();
        }
    }
    return std::nullopt;
}
} // namespace

namespace KeyboardInput
{
int key(const QKeyEvent& event, const QLocale& locale)
{
    const int pressed = event.key();
    if (pressed == Qt::Key_Dead_Circumflex) return Qt::Key_AsciiCircum;
    if (pressed == Qt::Key_Dead_Tilde) return Qt::Key_AsciiTilde;

    const bool isSeparator = pressed == Qt::Key_Period || pressed == Qt::Key_Comma;
    if (isSeparator == true && event.modifiers().testFlag(Qt::KeypadModifier) == true) return Qt::Key_Period;
    const QString text = event.text();
    if (text.size() != 1) return pressed;

    const QChar typed = text.at(0);
    if (typed.isDigit() == true)
    {
        return Qt::Key_0 + typed.digitValue();
    }
    if (text == locale.decimalPoint()) return Qt::Key_Period;
    if (isSeparator == true)
    {
        return text == locale.groupSeparator() ? Qt::Key_unknown : Qt::Key_Period;
    }
    switch (typed.unicode())
    {
        case u'×':
        case u'·':
            return Qt::Key_Asterisk;

        case u'÷':
            return Qt::Key_Slash;

        case u'−':
            return Qt::Key_Minus;

        case u'٪':
            return Qt::Key_Percent;

        case u'٫':
            return Qt::Key_Period;

        default:
            break;
    }
    if (typed.isLetter() == true && typed.unicode() > LAST_LATIN_LETTER)
    {
        return latinLetterAt(event.nativeScanCode()).value_or(pressed);
    }
    return pressed;
}

std::optional<int> digit(const int key)
{
    return key >= Qt::Key_0 && key <= Qt::Key_9 ? std::optional<int>(key - Qt::Key_0) : std::nullopt;
}

std::optional<int> numberKey(const QKeyEvent& event)
{
    const std::optional<int> typed = digit(event.key());
    if (typed.has_value() == true)
    {
        return typed;
    }
    const quint32 scanCode = event.nativeScanCode();
    if (scanCode >= SCAN_CODE_1 && scanCode < SCAN_CODE_1 + NUMBER_KEYS)
    {
        return static_cast<int>(scanCode - SCAN_CODE_1 + 1) % NUMBER_KEYS; // the 0 comes after the 9
    }
    return std::nullopt;
}
} // namespace KeyboardInput
