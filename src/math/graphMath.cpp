#include "graphMath.h"

#include <QRegularExpression>

#include <cmath>

namespace
{
const QStringList VARIABLES = {QStringLiteral("x"), QStringLiteral("y")};
constexpr int X = 0;
constexpr int Y = 1;

// Of a cell in the grid that a relation is drawn with.
constexpr int CORNERS = 4;

constexpr double DECIMAL = 10.0;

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

// Where the value changes sign between two corners of a cell.
QPointF crossing(const QPointF& a, const double valueA, const QPointF& b, const double valueB)
{
    const double share = valueA / (valueA - valueB);
    return a + (b - a) * share;
}
} // namespace

namespace GraphMath
{
std::expected<Equation, Expression::ParseError> Equation::parse(const QString& text, const QLocale& locale)
{
    using ParseError = Expression::ParseError;
    static const QRegularExpression functionPrefix(QStringLiteral(R"(^\s*(y|[a-zA-Z]\(x\))\s*=(.*)$)"));

    QString body = text;
    const QRegularExpressionMatch match = functionPrefix.match(text);
    if (match.hasMatch() == true)
    {
        body = match.captured(2);
    }
    Equation equation;
    const QStringList sides = body.split(QLatin1Char('='));
    if (sides.size() == 1)
    {
        const std::expected<Expression, ParseError> function = Expression::parse(body, VARIABLES, locale);
        if (function.has_value() == false)
        {
            return std::unexpected(function.error());
        }
        if (function->usesVariable(Y) == false)
        {
            equation.m_left = *function;
            return equation;
        }
        if (match.hasMatch() == false)
        {
            // "x + y" on its own is not an equation yet.
            return std::unexpected(ParseError{Expression::ParseErrorKind::Incomplete, QString()});
        }
    }

    const QStringList both = text.split(QLatin1Char('='));
    if (both.size() != 2)
    {
        return std::unexpected(ParseError{Expression::ParseErrorKind::Syntax, QStringLiteral("=")});
    }
    const std::expected<Expression, ParseError> left = Expression::parse(both.constFirst(), VARIABLES, locale);
    if (left.has_value() == false)
    {
        return std::unexpected(left.error());
    }
    const std::expected<Expression, ParseError> right = Expression::parse(both.constLast(), VARIABLES, locale);
    if (right.has_value() == false)
    {
        return std::unexpected(right.error());
    }
    equation.m_left = *left;
    equation.m_right = *right;
    return equation;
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

QList<QLineF> contour(const Relation& relation, const QRectF& view, const int columns, const int rows)
{
    const auto corner = [&view, columns, rows](const int column, const int row)
    {
        return QPointF(view.left() + view.width() * column / columns, view.top() + view.height() * row / rows);
    };
    QList<double> values((columns + 1) * (rows + 1));
    for (int row = 0; row <= rows; ++row)
    {
        for (int column = 0; column <= columns; ++column)
        {
            const QPointF point = corner(column, row);
            values[row * (columns + 1) + column] = relation(point.x(), point.y());
        }
    }

    QList<QLineF> segments;
    for (int row = 0; row < rows; ++row)
    {
        for (int column = 0; column < columns; ++column)
        {
            // Around the cell, so neighbors in the list share an edge.
            const QPointF points[CORNERS] = {corner(column, row), corner(column + 1, row),
                                             corner(column + 1, row + 1), corner(column, row + 1)};
            const int first = row * (columns + 1) + column;
            const int below = first + columns + 1;
            const double at[CORNERS] = {values.at(first), values.at(first + 1), values.at(below + 1), values.at(below)};
            QList<QPointF> crossings;
            for (int i = 0; i < CORNERS; ++i)
            {
                const int next = (i + 1) % CORNERS;
                if (std::isfinite(at[i]) == false || std::isfinite(at[next]) == false)
                {
                    crossings.clear();
                    break;
                }
                if ((at[i] < 0.0) != (at[next] < 0.0))
                {
                    crossings.append(crossing(points[i], at[i], points[next], at[next]));
                }
            }
            for (qsizetype i = 0; i + 1 < crossings.size(); i += 2)
            {
                segments.append(QLineF(crossings.at(i), crossings.at(i + 1)));
            }
        }
    }
    return segments;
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
