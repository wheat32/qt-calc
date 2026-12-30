#include "numberEntry.h"

namespace
{
const QString ZERO = QStringLiteral("0");
constexpr QLatin1Char POINT('.');
} // namespace

QString NumberEntry::text() const
{
    QString result = m_negative == true ? QStringLiteral("-") + m_mantissa : m_mantissa;
    if (m_hasExponent == true)
    {
        result += m_mantissa.contains(POINT) == true ? QStringLiteral("e") : QStringLiteral(".e");
        result += m_exponentNegative == true ? QLatin1Char('-') : QLatin1Char('+');
        result += m_exponent.isEmpty() == true ? ZERO : m_exponent;
    }
    return result;
}

Number NumberEntry::toNumber() const
{
    return Number::fromString(text()).value_or(Number());
}

bool NumberEntry::appendDigit(const int digit, const int maxDigits)
{
    const QString character = QString::number(digit);
    if (m_hasExponent == true)
    {
        if (m_exponent.size() >= MAX_EXPONENT_DIGITS) return false;
        m_exponent = m_exponent == ZERO ? character : m_exponent + character;
        return true;
    }
    if (m_mantissa == ZERO)
    {
        m_mantissa = character;
        return true;
    }
    qsizetype digits = m_mantissa.size() - m_mantissa.count(POINT);
    // The 0 in front of "0.5" is not one of the number's digits.
    if (m_mantissa.startsWith(QLatin1String("0.")) == true)
    {
        --digits;
    }
    if (digits >= maxDigits) return false;
    m_mantissa += character;
    return true;
}

bool NumberEntry::appendPoint()
{
    if (m_hasExponent == true || m_mantissa.contains(POINT) == true) return false;
    m_mantissa += POINT;
    return true;
}

bool NumberEntry::beginExponent()
{
    if (m_hasExponent == true) return false;
    m_hasExponent = true;
    return true;
}

bool NumberEntry::toggleSign()
{
    if (m_hasExponent == true)
    {
        m_exponentNegative = m_exponentNegative == false;
        return true;
    }
    if (toNumber().isZero() == true && m_negative == false && m_mantissa == ZERO) return false;
    m_negative = m_negative == false;
    return true;
}

bool NumberEntry::backspace()
{
    if (m_hasExponent == true)
    {
        if (m_exponent.isEmpty() == false)
        {
            m_exponent.chop(1);
            return true;
        }
        m_hasExponent = false;
        m_exponentNegative = false;
        return true;
    }
    if (m_mantissa == ZERO) return false;
    m_mantissa.chop(1);
    if (m_mantissa.isEmpty() == true)
    {
        m_mantissa = ZERO;
    }
    if (m_mantissa == ZERO)
    {
        m_negative = false;
    }
    return true;
}
