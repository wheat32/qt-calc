#pragma once

// numberFormat.h
// Turns numbers into the text the calculator shows, with the user's digits,
// decimal point and digit grouping.

#include <QLocale>
#include <QString>

#include "number.h"

namespace NumberFormat
{
struct Options
{
    // Significant digits shown at most: 16 in Standard, 32 in Scientific.
    int digits = 16;
    // Exactly this many decimal places; AUTO_DECIMALS for as many as needed.
    int decimals = AUTO_DECIMALS;
    // Always 1.5e+3 instead of 1,500 (the F-E key).
    bool scientific = false;
    bool grouping = true;

    static constexpr int AUTO_DECIMALS = -1;
};

[[nodiscard]] QString decimalPoint(const QLocale& locale);

// A calculated number: "1,234.5" or "1.5e+20".
[[nodiscard]] QString format(const Number& value, const Options& options, const QLocale& locale);

// Digits as they are typed, "1234." or "-0.50", with the locale's decimal
// point and grouping but otherwise untouched.
[[nodiscard]] QString formatTyped(const QString& digits, const QLocale& locale, bool grouping = true);

// The same number in the neutral form Number::fromString() reads: without
// grouping, with the digits 0 to 9 and "." as the decimal point. For pasted
// text.
[[nodiscard]] QString toNeutral(const QString& text, const QLocale& locale);
} // namespace NumberFormat
