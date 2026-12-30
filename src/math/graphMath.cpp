#include "graphMath.h"

#include <QRegularExpression>

#include <cmath>

namespace
{
const QStringList VARIABLES = {QStringLiteral("x"), QStringLiteral("y")};
constexpr int X = 0;
constexpr int Y = 1;

constexpr double DECIMAL = 10.0;
constexpr int FIELD_DIGITS = 8;
constexpr QChar LEFT_TO_RIGHT_MARK(0x200E);
constexpr QChar RIGHT_TO_LEFT_MARK(0x200F);

// Two neighboring points further apart than this part of the view's height
// are looked at more closely: a steep curve, or a jump?
constexpr double SUSPICIOUS_STEP = 0.25;
// Halving the gap this often leaves next to nothing of a steep curve's step,
// while a jump stays as large as it was.
constexpr int BISECTIONS = 30;
constexpr double JUMP_REMAINS = 0.5;

// Values further from the view than this many times its height are not worth
// their exact place, and would only overflow the painter's coordinates.
constexpr double FAR_AWAY = 50.0;

using Comparison = GraphMath::Equation::Comparison;

Comparison comparisonFrom(const QString& sign)
{
    if (sign == QLatin1String("<"))
    {
        return Comparison::Less;
    }
    if (sign == QLatin1String(">"))
    {
        return Comparison::Greater;
    }
    if (sign == QLatin1String("<=") || sign == QStringLiteral("\u2264"))
    {
        return Comparison::LessOrEqual;
    }
    if (sign == QLatin1String(">=") || sign == QStringLiteral("\u2265"))
    {
        return Comparison::GreaterOrEqual;
    }
    return Comparison::Equal;
}

// The comparison with its sides swapped.
Comparison mirrored(const Comparison comparison)
{
    switch (comparison)
    {
        case Comparison::Less:
            return Comparison::Greater;

        case Comparison::LessOrEqual:
            return Comparison::GreaterOrEqual;

        case Comparison::Greater:
            return Comparison::Less;

        case Comparison::GreaterOrEqual:
            return Comparison::LessOrEqual;

        default:
            return comparison;
    }
}

// Whether the function jumps somewhere between two points of its curve.
bool jumpsBetween(const GraphMath::Function& function, QPointF left, QPointF right)
{
    const double step = std::abs(right.y() - left.y());
    for (int i = 0; i < BISECTIONS; ++i)
    {
        const double x = (left.x() + right.x()) / 2.0;
        const QPointF middle(x, function(x));
        if (std::isfinite(middle.y()) == false) return true;
        // Follow the half that holds the larger part of the step.
        if (std::abs(middle.y() - left.y()) > std::abs(right.y() - middle.y()))
        {
            right = middle;
        }
        else
        {
            left = middle;
        }
    }
    return std::abs(right.y() - left.y()) > step * JUMP_REMAINS;
}
} // namespace

namespace GraphMath
{
std::expected<Equation, Expression::ParseError> Equation::parse(const QString& text, const QLocale& locale)
{
    using ParseError = Expression::ParseError;
    const auto read = [&locale](const QString& part)
    {
        return Expression::parse(part, VARIABLES, locale, Expression::Letters::Parameters);
    };
    static const QRegularExpression comparisons(QStringLiteral("<=|>=|[<>=\u2264\u2265]"));
    static const QRegularExpression functionName(QStringLiteral(R"(^\s*[a-zA-Z]\(x\)\s*$)"));

    Equation equation;
    const QRegularExpressionMatch sign = comparisons.match(text);
    if (sign.hasMatch() == false)
    {
        const std::expected<Expression, ParseError> function = read(text);
        if (function.has_value() == false)
        {
            return std::unexpected(function.error());
        }
        if (function->usesVariable(Y) == true)
        {
            // "x + y" on its own is not an equation yet.
            return std::unexpected(ParseError{Expression::ParseErrorKind::Incomplete, QString()});
        }
        equation.m_left = *function;
        return equation;
    }

    equation.m_comparison = comparisonFrom(sign.captured());
    const QString left = text.first(sign.capturedStart());
    const QString right = text.sliced(sign.capturedEnd());
    if (comparisons.match(right).hasMatch() == true)
    {
        return std::unexpected(ParseError{Expression::ParseErrorKind::Syntax, sign.captured()});
    }
    const std::expected<Expression, ParseError> rightSide = read(right);
    if (rightSide.has_value() == false)
    {
        return std::unexpected(rightSide.error());
    }
    const bool namesFunction = equation.isInequality() == false && functionName.match(left).hasMatch() == true;
    if ((left.trimmed() == VARIABLES.at(Y) || namesFunction == true) && rightSide->usesVariable(Y) == false)
    {
        equation.m_left = *rightSide;
        return equation;
    }
    const std::expected<Expression, ParseError> leftSide = read(left);
    if (leftSide.has_value() == false)
    {
        return std::unexpected(leftSide.error());
    }
    // "x^2 = y" is the same function the other way around.
    if (right.trimmed() == VARIABLES.at(Y) && leftSide->usesVariable(Y) == false)
    {
        equation.m_left = *leftSide;
        equation.m_comparison = mirrored(equation.m_comparison);
        return equation;
    }
    const bool usesNeither = leftSide->usesVariable(X) == false && leftSide->usesVariable(Y) == false
        && rightSide->usesVariable(X) == false && rightSide->usesVariable(Y) == false;
    if (usesNeither == true)
    {
        // "1 = 1" says nothing about the points of a graph.
        return std::unexpected(ParseError{Expression::ParseErrorKind::Syntax, sign.captured()});
    }
    equation.m_left = *leftSide;
    equation.m_right = *rightSide;
    return equation;
}

QStringList Equation::parameters() const
{
    QStringList names = m_left.parameters();
    if (m_right.has_value() == true)
    {
        names += m_right->parameters();
    }
    names.removeDuplicates();
    return names;
}

void Equation::setParameter(const QString& name, const double value)
{
    m_left.setParameter(name, value);
    if (m_right.has_value() == true)
    {
        m_right->setParameter(name, value);
    }
}

bool Equation::includesCurve() const
{
    return m_comparison != Comparison::Less && m_comparison != Comparison::Greater;
}

bool Equation::isTrue(const double x, const double y, const AngleUnit unit) const
{
    const double difference = value(x, y, unit);
    switch (m_comparison)
    {
        case Comparison::Less:
            return difference < 0.0;

        case Comparison::LessOrEqual:
            return difference <= 0.0;

        case Comparison::Greater:
            return difference > 0.0;

        case Comparison::GreaterOrEqual:
            return difference >= 0.0;

        default:
            return difference == 0.0;
    }
}

double Equation::at(const double x, const AngleUnit unit) const
{
    const double values[] = {x, 0.0};
    return m_left.evaluateFast(unit, values);
}

double Equation::value(const double x, const double y, const AngleUnit unit) const
{
    double values[2];
    values[X] = x;
    values[Y] = y;
    if (m_right.has_value() == false)
    {
        return y - m_left.evaluateFast(unit, values);
    }
    return m_left.evaluateFast(unit, values) - m_right->evaluateFast(unit, values);
}

QList<Polyline> curve(const Function& function, const QRectF& view, const int columns)
{
    QList<Polyline> lines;
    Polyline line;
    const auto endLine = [&lines, &line]()
    {
        if (line.size() > 1)
        {
            lines.append(line);
        }
        line.clear();
    };

    const double margin = view.height() * FAR_AWAY;
    std::optional<QPointF> previous;
    for (int i = 0; i <= columns; ++i)
    {
        const double x = view.left() + view.width() * i / columns;
        const double y = function(x);
        if (std::isfinite(y) == false)
        {
            endLine();
            previous.reset();
            continue;
        }
        const QPointF point(x, y);
        const bool suspicious = previous.has_value() == true
            && std::abs(y - previous->y()) > view.height() * SUSPICIOUS_STEP;
        if (suspicious == true && jumpsBetween(function, *previous, point) == true)
        {
            endLine();
        }
        line.append(QPointF(x, qBound(view.top() - margin, y, view.bottom() + margin)));
        previous = point;
    }
    endLine();
    return lines;
}

std::optional<double> numberFrom(const QString& text, const QLocale& locale)
{
    // Some languages have invisible marks beside a minus sign.
    QString visible = text;
    visible.remove(LEFT_TO_RIGHT_MARK);
    visible.remove(RIGHT_TO_LEFT_MARK);
    const std::expected<Expression, Expression::ParseError> expression = Expression::parse(visible, {}, locale);
    if (expression.has_value() == false)
    {
        return std::nullopt;
    }
    const double value = expression->evaluateFast(AngleUnit::Radians);
    if (std::isfinite(value) == false)
    {
        return std::nullopt;
    }
    return value;
}

QString textOf(const double value, const QLocale& locale)
{
    // The signs of some languages have another meaning in a calculation.
    QLocale plain = locale;
    plain.setNumberOptions(QLocale::OmitGroupSeparator);
    QString text = plain.toString(value, 'g', FIELD_DIGITS);
    text.replace(locale.exponential(), QStringLiteral("e"), Qt::CaseInsensitive);
    text.replace(locale.negativeSign(), QStringLiteral("-"));
    return text.replace(locale.positiveSign(), QStringLiteral("+"));
}

double gridStep(const double range, const double pixels, const double minimumPixels)
{
    if (range <= 0.0 || pixels <= 0.0)
    {
        return 1.0;
    }
    const double smallest = range * minimumPixels / pixels;
    const double power = std::pow(DECIMAL, std::floor(std::log10(smallest)));
    for (const double multiple : {1.0, 2.0, 5.0})
    {
        if (power * multiple >= smallest)
        {
            return power * multiple;
        }
    }
    return power * DECIMAL;
}
} // namespace GraphMath
