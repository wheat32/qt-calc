#pragma once

// graphMath.h
// What a graph is made of, without any drawing: reading an equation, the
// lines that make up its curve in the visible area, and the grid's spacing.
// An equation that is not a function of x is followed in contour.h, the area
// of an inequality is in region.h, and the points worth knowing in keyPoints.h.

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
// it cannot be written as a function, "x^2 + y^2 = 9". Or an inequality with
// one of < > <= >= in place of the equals sign. Other letters than x and y are
// its parameters, as in "y = ax^2 + b".
class Equation
{
public:
    enum class Comparison { Equal, Less, LessOrEqual, Greater, GreaterOrEqual };

    static std::expected<Equation, Expression::ParseError> parse(const QString& text,
                                                                 const QLocale& locale = QLocale::c());

    [[nodiscard]] QStringList parameters() const;
    void setParameter(const QString& name, double value);

    // An inequality has an area beside its curve, which is or is not part of it.
    [[nodiscard]] bool isInequality() const { return m_comparison != Comparison::Equal; }
    [[nodiscard]] bool includesCurve() const;
    // Whether the inequality is true at a point.
    [[nodiscard]] bool isTrue(double x, double y, AngleUnit unit) const;

    // Whether y is a function of x. Otherwise the curve is where value() is 0.
    [[nodiscard]] bool isFunction() const { return m_right.has_value() == false; }
    // The function at x. Only when isFunction().
    [[nodiscard]] double at(double x, AngleUnit unit) const;
    // The left side less the right side at a point.
    [[nodiscard]] double value(double x, double y, AngleUnit unit) const;

private:
    Expression m_left; // the whole function when there is no right side
    std::optional<Expression> m_right;
    Comparison m_comparison = Comparison::Equal; // of the left side, or of y with the function
};

using Function = std::function<double(double)>;
using Polyline = QList<QPointF>;

// The curve of `function` between the left and right of `view`, `columns`
// points wide. It is split where the function has no value or jumps, so the
// branches of tan(x) are not joined by a vertical line.
[[nodiscard]] QList<Polyline> curve(const Function& function, const QRectF& view, int columns);

// A number typed into one of the graph's fields, which may also be a short
// calculation such as "2pi"; nothing when it is neither.
[[nodiscard]] std::optional<double> numberFrom(const QString& text, const QLocale& locale);

// A number for such a field, which numberFrom() can read again.
[[nodiscard]] QString textOf(double value, const QLocale& locale);

// The distance between grid lines, 1, 2 or 5 times a power of ten, that puts
// them at least `minimumPixels` apart when `range` is `pixels` long.
[[nodiscard]] double gridStep(double range, double pixels, double minimumPixels);
} // namespace GraphMath
