#include "programmerEngine.h"

#include <QLocale>

namespace
{
constexpr int MAX_BITS = 64;
constexpr int DECIMAL = 10;

constexpr int DECIMAL_GROUP = 3;
constexpr int OCTAL_GROUP   = 3;
constexpr int BIT_GROUP     = 4; // hexadecimal and binary

constexpr int PRECEDENCE_OR      = 0;
constexpr int PRECEDENCE_AND     = 1;
constexpr int PRECEDENCE_SUM     = 2;
constexpr int PRECEDENCE_PRODUCT = 3;

QString grouped(const QString& digits, const int size, const QString& separator)
{
    QString text;
    for (qsizetype i = 0; i < digits.size(); ++i)
    {
        if (i > 0 && (digits.size() - i) % size == 0)
        {
            text += separator;
        }
        text += digits.at(i);
    }
    return text;
}
} // namespace

quint64 ProgrammerEngine::masked(const quint64 value) const
{
    if (bits() == MAX_BITS)
    {
        return value;
    }
    return value & ((quint64(1) << bits()) - 1);
}

qint64 ProgrammerEngine::wrapped(const quint64 value) const
{
    const quint64 low = masked(value);
    const bool negative = ((low >> (bits() - 1)) & 1) != 0;
    if (negative == true && bits() < MAX_BITS)
    {
        return static_cast<qint64>(low | ~((quint64(1) << bits()) - 1));
    }
    return static_cast<qint64>(low);
}

void ProgrammerEngine::setBase(const Base base)
{
    m_base = base;
    // Typing on would continue the old base's digits; start a new number.
    if (m_state.entering == true)
    {
        m_state.entering = false;
    }
}

void ProgrammerEngine::setWordSize(const WordSize size)
{
    m_wordSize = size;
    m_state.value = wrapped(static_cast<quint64>(m_state.value));
    m_state.repeatOperand = wrapped(static_cast<quint64>(m_state.repeatOperand));
    m_state.beforeOperator.reset();
    for (Frame& frame : m_state.frames)
    {
        for (qint64& value : frame.values)
        {
            value = wrapped(static_cast<quint64>(value));
        }
    }
}

QString ProgrammerEngine::formatted(const qint64 value, const Base base) const
{
    if (base == Base::Decimal)
    {
        // Not QLocale::toString(): some locales skip the separator in 1234.
        QString digits = QString::number(value);
        const bool negative = digits.startsWith(QLatin1Char('-'));
        if (negative == true)
        {
            digits.remove(0, 1);
        }
        const QString text = grouped(digits, DECIMAL_GROUP, QLocale().groupSeparator());
        return negative == true ? QLatin1Char('-') + text : text;
    }
    QString digits = QString::number(masked(static_cast<quint64>(value)), static_cast<int>(base)).toUpper();
    if (base == Base::Binary && digits != QLatin1String("0"))
    {
        const qsizetype width = (digits.size() + BIT_GROUP - 1) / BIT_GROUP * BIT_GROUP;
        digits = digits.rightJustified(width, QLatin1Char('0'));
    }
    return grouped(digits, base == Base::Octal ? OCTAL_GROUP : BIT_GROUP, QStringLiteral(" "));
}

void ProgrammerEngine::digit(const int digit)
{
    const int radix = static_cast<int>(m_base);
    if (digit >= radix) return;
    saveForUndo();
    if (m_state.entering == false)
    {
        beginOperand();
        setOperand(0, {});
        m_state.entering = true;
    }

    // Digits that no longer fit the word are ignored, as in Windows.
    if (m_base == Base::Decimal)
    {
        const bool negative = m_state.value < 0;
        qint64 next = 0;
        if (qMulOverflow(m_state.value, static_cast<qint64>(DECIMAL), &next) == true) return;
        const bool overflows = negative == true ? qSubOverflow(next, static_cast<qint64>(digit), &next)
                                                : qAddOverflow(next, static_cast<qint64>(digit), &next);
        if (overflows == true || wrapped(static_cast<quint64>(next)) != next) return;
        m_state.value = next;
        return;
    }
    const quint64 current = masked(static_cast<quint64>(m_state.value));
    const quint64 largest = masked(~quint64(0));
    if (current > (largest - static_cast<quint64>(digit)) / static_cast<quint64>(radix)) return;
    m_state.value = wrapped(current * static_cast<quint64>(radix) + static_cast<quint64>(digit));
}

void ProgrammerEngine::backspace()
{
    if (m_state.error.has_value() == true)
    {
        clear();
        return;
    }
    if (m_state.entering == false) return;
    saveForUndo();
    if (m_base == Base::Decimal)
    {
        m_state.value /= DECIMAL;
        return;
    }
    m_state.value = wrapped(masked(static_cast<quint64>(m_state.value)) / static_cast<quint64>(m_base));
}

void ProgrammerEngine::toggleSign()
{
    if (m_state.error.has_value() == true) return;
    saveForUndo();
    const qint64 negated = wrapped(quint64(0) - static_cast<quint64>(m_state.value));
    if (m_state.entering == true)
    {
        m_state.value = negated;
        return;
    }
    applyFunction(QStringLiteral("negate"), negated);
}

void ProgrammerEngine::bitwiseNot()
{
    if (m_state.error.has_value() == true) return;
    saveForUndo();
    applyFunction(QStringLiteral("NOT"), wrapped(~static_cast<quint64>(m_state.value)));
}

void ProgrammerEngine::shiftLeft()
{
    if (m_shiftMode == ShiftMode::Rotate || m_shiftMode == ShiftMode::RotateThroughCarry)
    {
        rotate(true);
        return;
    }
    pressOperator(BitOperator::ShiftLeft);
}

void ProgrammerEngine::shiftRight()
{
    if (m_shiftMode == ShiftMode::Rotate || m_shiftMode == ShiftMode::RotateThroughCarry)
    {
        rotate(false);
        return;
    }
    pressOperator(BitOperator::ShiftRight);
}

void ProgrammerEngine::rotate(const bool left)
{
    if (m_state.error.has_value() == true) return;
    saveForUndo();
    const quint64 current = masked(static_cast<quint64>(m_state.value));
    const bool highBit = ((current >> (bits() - 1)) & 1) != 0;
    const bool lowBit = (current & 1) != 0;
    const bool throughCarry = m_shiftMode == ShiftMode::RotateThroughCarry;
    const bool out = left == true ? highBit : lowBit;
    const bool in = throughCarry == true ? m_carry : out;
    if (throughCarry == true)
    {
        m_carry = out;
    }
    const quint64 rotated = left == true
        ? (current << 1) | static_cast<quint64>(in)
        : (current >> 1) | (static_cast<quint64>(in) << (bits() - 1));
    applyFunction(left == true ? QStringLiteral("RoL") : QStringLiteral("RoR"), wrapped(rotated));
}

bool ProgrammerEngine::bit(const int index) const
{
    return ((static_cast<quint64>(m_state.value) >> index) & 1) != 0;
}

void ProgrammerEngine::toggleBit(const int index)
{
    if (index < 0 || index >= bits()) return;
    const quint64 toggled = static_cast<quint64>(m_state.value) ^ (quint64(1) << index);
    saveForUndo();
    beginOperand();
    setOperand(wrapped(toggled), {});
}

bool ProgrammerEngine::paste(const QString& text)
{
    QString digits = text.trimmed().toLower();
    digits.remove(QLatin1Char(' '));
    digits.remove(QLatin1Char('_'));
    digits.remove(QLocale().groupSeparator());
    for (QChar& c : digits)
    {
        if (c.isDigit() == true)
        {
            c = QChar(QLatin1Char('0').unicode() + c.digitValue());
        }
    }
    int radix = static_cast<int>(m_base);
    static const QList<std::pair<QString, Base>> prefixes = {
        {QStringLiteral("0x"), Base::Hexadecimal},
        {QStringLiteral("0o"), Base::Octal},
        {QStringLiteral("0b"), Base::Binary},
    };
    for (const auto& [prefix, prefixBase] : prefixes)
    {
        // "0b1" is also a hexadecimal number.
        const bool ambiguous = prefixBase == Base::Binary && m_base == Base::Hexadecimal;
        if (ambiguous == false && digits.startsWith(prefix) == true)
        {
            digits = digits.sliced(prefix.size());
            radix = static_cast<int>(prefixBase);
            break;
        }
    }
    bool ok = false;
    const qint64 value = radix == DECIMAL ? digits.toLongLong(&ok, radix)
                                          : static_cast<qint64>(digits.toULongLong(&ok, radix));
    if (ok == false) return false;
    insertValue(wrapped(static_cast<quint64>(value)));
    return true;
}

ProgrammerEngine::Result ProgrammerEngine::apply(const BitOperator op, const qint64& a, const qint64& b) const
{
    const quint64 left = static_cast<quint64>(a);
    const quint64 right = static_cast<quint64>(b);
    switch (op)
    {
        case BitOperator::Add:
            return wrapped(left + right);

        case BitOperator::Subtract:
            return wrapped(left - right);

        case BitOperator::Multiply:
            return wrapped(left * right);

        case BitOperator::Divide:
            if (b == 0)
            {
                return std::unexpected(a == 0 ? MathError::Undefined : MathError::DivideByZero);
            }
            // The smallest number divided by -1 does not fit; it wraps to itself.
            return b == -1 ? wrapped(quint64(0) - left) : wrapped(static_cast<quint64>(a / b));

        case BitOperator::Modulo:
            if (b == 0)
            {
                return std::unexpected(MathError::Undefined);
            }
            return b == -1 ? 0 : a % b;

        case BitOperator::And:
            return a & b;

        case BitOperator::Or:
            return a | b;

        case BitOperator::Xor:
            return a ^ b;

        case BitOperator::Nand:
            return wrapped(~(left & right));

        case BitOperator::Nor:
            return wrapped(~(left | right));

        case BitOperator::ShiftLeft:
            if (b < 0)
            {
                return std::unexpected(MathError::Undefined);
            }
            return b >= bits() ? 0 : wrapped(left << b);

        case BitOperator::ShiftRight:
            if (b < 0)
            {
                return std::unexpected(MathError::Undefined);
            }
            if (m_shiftMode == ShiftMode::Logical)
            {
                return b >= bits() ? 0 : wrapped(masked(left) >> b);
            }
            return a >> qMin(b, static_cast<qint64>(MAX_BITS - 1));
    }
    return std::unexpected(MathError::InvalidInput);
}

int ProgrammerEngine::precedence(const BitOperator op) const
{
    switch (op)
    {
        case BitOperator::Or:
        case BitOperator::Xor:
            return PRECEDENCE_OR;

        case BitOperator::And:
        case BitOperator::Nand:
        case BitOperator::Nor:
            return PRECEDENCE_AND;

        case BitOperator::Add:
        case BitOperator::Subtract:
            return PRECEDENCE_SUM;

        default:
            return PRECEDENCE_PRODUCT;
    }
}

QString ProgrammerEngine::symbol(const BitOperator op) const
{
    switch (op)
    {
        case BitOperator::Add:
            return QStringLiteral("+");

        case BitOperator::Subtract:
            return QStringLiteral("-");

        case BitOperator::Multiply:
            return QStringLiteral("\u00D7");

        case BitOperator::Divide:
            return QStringLiteral("\u00F7");

        case BitOperator::Modulo:
            return QStringLiteral("%");

        case BitOperator::And:
            return QStringLiteral("AND");

        case BitOperator::Or:
            return QStringLiteral("OR");

        case BitOperator::Xor:
            return QStringLiteral("XOR");

        case BitOperator::Nand:
            return QStringLiteral("NAND");

        case BitOperator::Nor:
            return QStringLiteral("NOR");

        case BitOperator::ShiftLeft:
            return QStringLiteral("Lsh");

        case BitOperator::ShiftRight:
            return QStringLiteral("Rsh");
    }
    return QString();
}
