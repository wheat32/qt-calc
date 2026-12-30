#pragma once

// numberEntry.h
// A number while it is being typed, digit by digit: "1.50" stays "1.50", and
// "3e" waits for its exponent.

#include <QString>

#include "../math/number.h"

class NumberEntry
{
public:
    // The number typed so far with "." as its decimal point: "-1.50", "3.e+0".
    [[nodiscard]] QString text() const;
    [[nodiscard]] Number toNumber() const;
    [[nodiscard]] bool hasExponent() const { return m_hasExponent; }

    // Each of these returns whether it changed anything.
    bool appendDigit(int digit, int maxDigits);
    bool appendPoint();
    // Starts the exponent (the exp key).
    bool beginExponent();
    // The exponent's sign once there is one, otherwise the number's.
    bool toggleSign();
    bool backspace();

private:
    static constexpr int MAX_EXPONENT_DIGITS = 4;

    QString m_mantissa = QStringLiteral("0");
    QString m_exponent;
    bool m_negative = false;
    bool m_hasExponent = false;
    bool m_exponentNegative = false;
};
