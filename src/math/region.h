#pragma once

// region.h
// The area of an inequality such as "y > x^2": which parts of a graph to fill.

#include <QImage>
#include <QList>
#include <QRectF>
#include <QSize>

#include <functional>

#include "graphMath.h"

namespace GraphMath
{
using Condition = std::function<bool(double, double)>;

// A picture of `view`, `size` pixels large, that holds how much of each pixel
// the condition is true for (QImage::Format_Alpha8, y growing upward in `view`
// and the picture's first row at its top). `edges` are the lines where the
// condition may change; it is looked at closely along them, and in larger
// cells everywhere else.
[[nodiscard]] QImage region(const Condition& condition, const QRectF& view, const QSize& size,
                            const QList<Polyline>& edges);
} // namespace GraphMath
