#pragma once

// keyPoints.h
// The points of a graph that are worth knowing exactly: where a curve crosses
// the axes or another curve, and where it is highest and lowest.

#include <QList>
#include <QPointF>
#include <QRectF>
#include <QSize>

#include "contour.h"
#include "graphMath.h"

namespace GraphMath
{
struct KeyPoint
{
    // Of several at one place the first one counts.
    enum class Kind { Intersection, Maximum, Minimum, Zero, YIntercept };

    QPointF point;
    Kind kind;
    int curve; // the index in the list; for an intersection, of the first one
};

// What there is to know about a curve.
struct CurveShape
{
    Function function; // y for an x; empty for a curve that is no function of x
    Relation relation; // 0 on the curve
    QList<Polyline> lines; // only needed for a curve that is no function of x
};

// The key points inside `view`, which is `size` pixels large. Where a curve has
// so many of one kind that they would hide it, that kind is left out.
[[nodiscard]] QList<KeyPoint> keyPoints(const QList<CurveShape>& curves, const QRectF& view, const QSize& size);
} // namespace GraphMath
