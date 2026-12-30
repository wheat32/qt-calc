#pragma once

// contour.h
// The curve of an equation that is not a function of x, such as
// "x^2 + y^2 = 9": all points where the left side less the right side is 0.

#include <QList>
#include <QRectF>

#include <functional>

#include "graphMath.h"

namespace GraphMath
{
using Relation = std::function<double(double, double)>;

// The lines along which `relation` is 0 inside `view` (and up to a cell around
// it), looked for in a grid of `columns` by `rows` cells. Parts of the curve
// that are closer together than a cell, cross each other or only touch 0 are
// found as well. A closed line ends with its first point.
[[nodiscard]] QList<Polyline> contour(const Relation& relation, const QRectF& view, int columns, int rows);
} // namespace GraphMath
