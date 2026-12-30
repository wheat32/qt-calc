#include "calculatorEngine.h"

namespace
{
constexpr qint64 PERCENT = 100;

constexpr int PRECEDENCE_SUM     = 1;
constexpr int PRECEDENCE_PRODUCT = 2;
constexpr int PRECEDENCE_POWER   = 3;

// The mark Windows Calculator puts on a trigonometric function's name for the
// angle unit it was calculated in.
QString angleMark(const AngleUnit unit)
{
    switch (unit)
    {
        case AngleUnit::Radians:
            return QStringLiteral("\u1D63"); // subscript r

        case AngleUnit::Gradians:
            return QStringLiteral("\u2089"); // subscript 9, for a g

        default:
            return QStringLiteral("\u2080"); // subscript 0, for the degree sign
    }
}

struct FunctionResult
{
    QString name;
    MathResult value;
};

FunctionResult evaluate(const CalcFunction function, const Number& x, const AngleUnit unit)
{
    const QString mark = angleMark(unit);
    const QString inverse = QStringLiteral("\u207B\u00B9"); // superscript -1
    switch (function)
    {
        case CalcFunction::Square:
            return {QStringLiteral("sqr"), Math::square(x)};

        case CalcFunction::Cube:
            return {QStringLiteral("cube"), Math::cube(x)};

        case CalcFunction::SquareRoot:
            return {QStringLiteral("\u221A"), Math::squareRoot(x)};

        case CalcFunction::CubeRoot:
            return {QStringLiteral("cuberoot"), Math::cubeRoot(x)};

        case CalcFunction::Reciprocal:
            return {QStringLiteral("1/"), Math::reciprocal(x)};

        case CalcFunction::Absolute:
            return {QStringLiteral("abs"), Math::absolute(x)};

        case CalcFunction::Factorial:
            return {QStringLiteral("fact"), Math::factorial(x)};

        case CalcFunction::PowerOfTen:
            return {QStringLiteral("10^"), Math::powerOfTen(x)};

        case CalcFunction::PowerOfTwo:
            return {QStringLiteral("2^"), Math::powerOfTwo(x)};

        case CalcFunction::Exponential:
            return {QStringLiteral("e^"), Math::exponential(x)};

        case CalcFunction::CommonLogarithm:
            return {QStringLiteral("log"), Math::commonLogarithm(x)};

        case CalcFunction::NaturalLogarithm:
            return {QStringLiteral("ln"), Math::naturalLogarithm(x)};

        case CalcFunction::Floor:
            return {QStringLiteral("floor"), Math::floor(x)};

        case CalcFunction::Ceiling:
            return {QStringLiteral("ceil"), Math::ceiling(x)};

        case CalcFunction::ToDms:
            return {QStringLiteral("dms"), Math::toDegreesMinutesSeconds(x)};

        case CalcFunction::FromDms:
            return {QStringLiteral("degrees"), Math::fromDegreesMinutesSeconds(x)};

        case CalcFunction::Sine:
            return {QStringLiteral("sin") + mark, Math::sine(x, unit)};

        case CalcFunction::Cosine:
            return {QStringLiteral("cos") + mark, Math::cosine(x, unit)};

        case CalcFunction::Tangent:
            return {QStringLiteral("tan") + mark, Math::tangent(x, unit)};

        case CalcFunction::Secant:
            return {QStringLiteral("sec") + mark, Math::secant(x, unit)};

        case CalcFunction::Cosecant:
            return {QStringLiteral("csc") + mark, Math::cosecant(x, unit)};

        case CalcFunction::Cotangent:
            return {QStringLiteral("cot") + mark, Math::cotangent(x, unit)};

        case CalcFunction::ArcSine:
            return {QStringLiteral("sin") + mark + inverse, Math::arcsine(x, unit)};

        case CalcFunction::ArcCosine:
            return {QStringLiteral("cos") + mark + inverse, Math::arccosine(x, unit)};

        case CalcFunction::ArcTangent:
            return {QStringLiteral("tan") + mark + inverse, Math::arctangent(x, unit)};

        case CalcFunction::ArcSecant:
            return {QStringLiteral("sec") + mark + inverse, Math::arcsecant(x, unit)};

        case CalcFunction::ArcCosecant:
            return {QStringLiteral("csc") + mark + inverse, Math::arccosecant(x, unit)};

        case CalcFunction::ArcCotangent:
            return {QStringLiteral("cot") + mark + inverse, Math::arccotangent(x, unit)};

        case CalcFunction::SineH:
            return {QStringLiteral("sinh"), Math::hyperbolicSine(x)};

        case CalcFunction::CosineH:
            return {QStringLiteral("cosh"), Math::hyperbolicCosine(x)};

        case CalcFunction::TangentH:
            return {QStringLiteral("tanh"), Math::hyperbolicTangent(x)};

        case CalcFunction::SecantH:
            return {QStringLiteral("sech"), Math::hyperbolicSecant(x)};

        case CalcFunction::CosecantH:
            return {QStringLiteral("csch"), Math::hyperbolicCosecant(x)};

        case CalcFunction::CotangentH:
            return {QStringLiteral("coth"), Math::hyperbolicCotangent(x)};

        case CalcFunction::ArcSineH:
            return {QStringLiteral("sinh") + inverse, Math::inverseHyperbolicSine(x)};

        case CalcFunction::ArcCosineH:
            return {QStringLiteral("cosh") + inverse, Math::inverseHyperbolicCosine(x)};

        case CalcFunction::ArcTangentH:
            return {QStringLiteral("tanh") + inverse, Math::inverseHyperbolicTangent(x)};

        case CalcFunction::ArcSecantH:
            return {QStringLiteral("sech") + inverse, Math::inverseHyperbolicSecant(x)};

        case CalcFunction::ArcCosecantH:
            return {QStringLiteral("csch") + inverse, Math::inverseHyperbolicCosecant(x)};

        case CalcFunction::ArcCotangentH:
            return {QStringLiteral("coth") + inverse, Math::inverseHyperbolicCotangent(x)};
    }
    return {QString(), std::unexpected(MathError::InvalidInput)};
}
} // namespace

CalculatorEngine::CalculatorEngine(const Order order, const QLocale& locale) : m_order(order), m_locale(locale)
{
    m_format.digits = order == Order::Precedence ? SCIENTIFIC_DIGITS : STANDARD_DIGITS;
}

QString CalculatorEngine::displayText() const
{
    if (m_state.entering == true)
    {
        return NumberFormat::formatTyped(m_state.entry.text(), m_locale, m_format.grouping);
    }
    return formatted(m_state.value);
}

QString CalculatorEngine::formatted(const Number& value) const
{
    return NumberFormat::format(value, m_format, m_locale);
}

QString CalculatorEngine::operandText(const Number& value) const
{
    // Always every digit: the expression says what was calculated with, even
    // when results are rounded to a few decimals.
    NumberFormat::Options options = m_format;
    options.decimals = NumberFormat::Options::AUTO_DECIMALS;
    return NumberFormat::format(value, options, m_locale);
}

void CalculatorEngine::beginEntry()
{
    if (m_state.entering == true) return;
    beginOperand();
    setOperand(Number(), {});
    m_state.entry = NumberEntry();
    m_state.entering = true;
}

void CalculatorEngine::entryChanged()
{
    m_state.value = m_state.entry.toNumber();
}

void CalculatorEngine::digit(const int digit)
{
    saveForUndo();
    beginEntry();
    m_state.entry.appendDigit(digit, m_format.digits);
    entryChanged();
}

void CalculatorEngine::decimalPoint()
{
    saveForUndo();
    beginEntry();
    m_state.entry.appendPoint();
    entryChanged();
}

void CalculatorEngine::exponent()
{
    if (m_state.entering == false) return;
    saveForUndo();
    m_state.entry.beginExponent();
    entryChanged();
}

void CalculatorEngine::toggleSign()
{
    if (m_state.error.has_value() == true) return;
    if (m_state.entering == true)
    {
        saveForUndo();
        m_state.entry.toggleSign();
        entryChanged();
        return;
    }
    if (m_state.value.isZero() == true) return;
    saveForUndo();
    applyFunction(QStringLiteral("negate"), Math::negate(m_state.value));
}

void CalculatorEngine::backspace()
{
    if (m_state.error.has_value() == true)
    {
        clear();
        return;
    }
    if (m_state.entering == false) return;
    saveForUndo();
    m_state.entry.backspace();
    entryChanged();
}

void CalculatorEngine::percent()
{
    if (m_state.error.has_value() == true) return;
    saveForUndo();
    Result result = Math::divide(m_state.value, Number(PERCENT));
    if (m_state.finished == false)
    {
        const Frame& frame = m_state.frames.constLast();
        const bool ofFirstOperand = frame.operators.isEmpty() == false
            && precedence(frame.operators.constLast()) == PRECEDENCE_SUM && result.has_value() == true
            && (frame.operators.constLast() == CalcOperator::Add
                || frame.operators.constLast() == CalcOperator::Subtract);
        if (ofFirstOperand == true)
        {
            result = Math::multiply(frame.values.constLast(), *result);
        }
    }
    else
    {
        m_state = State();
    }
    if (result.has_value() == false) return;
    setOperand(*result, {Token(*result)});
}

void CalculatorEngine::apply(const CalcFunction function)
{
    if (m_state.error.has_value() == true) return;
    saveForUndo();
    const FunctionResult result = evaluate(function, m_state.value, m_angleUnit);
    applyFunction(result.name, result.value);
}

void CalculatorEngine::insertConstant(const Number& value, const QString& name)
{
    saveForUndo();
    beginOperand();
    setOperand(value, {Token(name)});
}

bool CalculatorEngine::paste(const QString& text)
{
    const std::optional<Number> value = Number::fromString(NumberFormat::toNeutral(text, m_locale));
    if (value.has_value() == false) return false;
    insertValue(*value);
    return true;
}

CalculatorEngine::Result CalculatorEngine::apply(const CalcOperator op, const Number& a, const Number& b) const
{
    switch (op)
    {
        case CalcOperator::Add:
            return Math::add(a, b);

        case CalcOperator::Subtract:
            return Math::subtract(a, b);

        case CalcOperator::Multiply:
            return Math::multiply(a, b);

        case CalcOperator::Divide:
            return Math::divide(a, b);

        case CalcOperator::Modulo:
            return Math::modulo(a, b);

        case CalcOperator::Power:
            return Math::power(a, b);

        case CalcOperator::Root:
            return Math::root(a, b);

        case CalcOperator::LogBase:
            return Math::logarithm(a, b);
    }
    return std::unexpected(MathError::InvalidInput);
}

int CalculatorEngine::precedence(const CalcOperator op) const
{
    if (m_order == Order::LeftToRight)
    {
        return PRECEDENCE_SUM;
    }
    switch (op)
    {
        case CalcOperator::Add:
        case CalcOperator::Subtract:
            return PRECEDENCE_SUM;

        case CalcOperator::Multiply:
        case CalcOperator::Divide:
        case CalcOperator::Modulo:
            return PRECEDENCE_PRODUCT;

        default:
            return PRECEDENCE_POWER;
    }
}

QString CalculatorEngine::symbol(const CalcOperator op) const
{
    switch (op)
    {
        case CalcOperator::Add:
            return QStringLiteral("+");

        case CalcOperator::Subtract:
            return QStringLiteral("-");

        case CalcOperator::Multiply:
            return QStringLiteral("\u00D7");

        case CalcOperator::Divide:
            return QStringLiteral("\u00F7");

        case CalcOperator::Modulo:
            return QStringLiteral("Mod");

        case CalcOperator::Power:
            return QStringLiteral("^");

        case CalcOperator::Root:
            return QStringLiteral("yroot");

        case CalcOperator::LogBase:
            return QStringLiteral("log base");
    }
    return QString();
}
