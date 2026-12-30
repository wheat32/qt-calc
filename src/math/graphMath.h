#pragma once

// graphMath.h
// What a graph is made of, without any drawing: reading an equation, the
// lines that make up its curve in the visible area, and the grid's spacing.

#include <QLineF>
#include <QList>
#include <QLocale>
#include <QPointF>
#include <QRectF>
#include <QString>

#include <expected>
#include <functional>
#include <optional>

#include "expression.h"

namespace GraphMath
{
// An equation as it was typed: "x^2", "y = 2x + 1", "f(x) = sin(x)" or, when
// it cannot be written as a function, "x^2 + y^2 = 9".
class Equation
{
public:
    static std::expected<Equation, Expression::ParseError> parse(const QString& text,
                                                                 const QLocale& locale = QLocale::c());

    // Whether y is a function of x. Otherwise the curve is where value() is 0.
    [[nodiscard]] bool isFunction() const { return m_right.has_value() == false; }
    // The function at x. Only when isFunction().
    [[nodiscard]] double at(double x, AngleUnit unit) const;
    // The left side less the right side at a point.
    [[nodiscard]] double value(double x, double y, AngleUnit unit) const;

private:
    Expression m_left; // the whole function when there is no right side
    std::optional<Expression> m_right;
};

using Function = std::function<double(double)>;
using Relation = std::function<double(double, double)>;
using Polyline = QList<QPointF>;

// The curve of `function` between the left and right of `view`, `columns`
// points wide. It is split where the function has no value or jumps, so the
// branches of tan(x) are not joined by a vertical line.
[[nodiscard]] QList<Polyline> curve(const Function& function, const QRectF& view, int columns);

// The line segments along which `relation` is 0 inside `view`, looked for in
// a grid of `columns` by `rows` cells (marching squares).
[[nodiscard]] QList<QLineF> contour(const Relation& relation, const QRectF& view, int columns, int rows);

// The distance between grid lines, 1, 2 or 5 times a power of ten, that puts
// them at least `minimumPixels` apart when `range` is `pixels` long.
[[nodiscard]] double gridStep(double range, double pixels, double minimumPixels);
} // namespace GraphMath
