#include "keyPoints.h"

#include <QHash>

#include <algorithm>
#include <cmath>
#include <optional>
#include <vector>

// A function is looked at once for each pixel of the view's width. Between two
// of those places a change of sign is a zero, and three places with the middle
// one on top are a maximum; both are then narrowed down. Curves that are no
// functions of x are looked for along the lines drawn for them, and their
// points are made exact with Newton's method.

namespace
{
using GraphMath::CurveShape;
using GraphMath::Function;
using GraphMath::KeyPoint;
using GraphMath::Polyline;
using GraphMath::Relation;
using Kind = GraphMath::KeyPoint::Kind;

// Halving a pixel this often leaves nothing of it.
constexpr int ROOT_STEPS = 60;
// What is left of the values around a zero; more is a jump over it.
constexpr double ROOT_REMAINS = 1e-3;
// The same where the function only touches 0.
constexpr double TOUCH_REMAINS = 1e-9;
constexpr double GOLDEN_PART = 0.381966;
constexpr int GOLDEN_STEPS = 60;
// A highest point is at most this many times as far above the places beside it
// as the pixel next to it; more is a pole.
constexpr double POLE_RISE = 2.0;
// How far beside a highest point to look for a jump, in pixels, and how much
// of its height may be missing there.
constexpr double JUMP_DISTANCE = 1e-4;
constexpr double JUMP_REMAINS = 0.5;
// Differences below this part of the value are rounding errors.
constexpr double ROUNDING = 1e-11;
// Equal values side by side that can still be the two sides of one top.
constexpr int MAX_FLAT = 2;

constexpr int NEWTON_STEPS = 30;
constexpr double NEWTON_DONE = 1e-13; // of the view's size
constexpr double DERIVATIVE_STEP = 1e-2; // in pixels
constexpr double SINGULAR = 1e-9;
// A point further from where it was looked for, in pixels, is another one.
constexpr double MAX_DRIFT = 12.0;

// Points closer together than this many pixels are drawn as one.
constexpr double SAME_PLACE = 4.0;
// The pixels of the view's width that each point of a kind needs.
constexpr double PIXELS_PER_POINT = 18.0;
// Lines are compared where they pass through the same square of this size.
constexpr double BUCKET_PIXELS = 8.0;
// The lines of a pattern that fills the view are not worth comparing.
constexpr qsizetype MAX_SEGMENTS = 20000;

struct Samples
{
    std::vector<double> at;
    std::vector<double> values;
};

Samples sample(const Function& function, const double from, const double to, const int steps)
{
    Samples samples;
    samples.at.reserve(static_cast<size_t>(steps) + 1);
    samples.values.reserve(static_cast<size_t>(steps) + 1);
    for (int i = 0; i <= steps; ++i)
    {
        const double at = from + (to - from) * i / steps;
        samples.at.push_back(at);
        samples.values.push_back(function(at));
    }
    return samples;
}

// The zero between two places with different signs, unless the value jumps.
std::optional<double> rootBetween(const Function& function, double a, double b)
{
    double left = function(a);
    double right = function(b);
    const double around = std::max(std::abs(left), std::abs(right));
    for (int i = 0; i < ROOT_STEPS; ++i)
    {
        const double at = (a + b) / 2.0;
        const double value = function(at);
        if (std::isfinite(value) == false)
        {
            return std::nullopt;
        }
        if (value == 0.0)
        {
            return at;
        }
        if ((value < 0.0) == (left < 0.0))
        {
            a = at;
            left = value;
        }
        else
        {
            b = at;
            right = value;
        }
    }
    if (std::max(std::abs(left), std::abs(right)) > around * ROOT_REMAINS)
    {
        return std::nullopt;
    }
    return std::abs(left) < std::abs(right) ? a : b;
}

// Where the function is lowest between two places.
double lowestBetween(const Function& function, double a, double b)
{
    double left = a + (b - a) * GOLDEN_PART;
    double right = b - (b - a) * GOLDEN_PART;
    double leftValue = function(left);
    double rightValue = function(right);
    for (int i = 0; i < GOLDEN_STEPS; ++i)
    {
        if (leftValue < rightValue)
        {
            b = right;
            right = left;
            rightValue = leftValue;
            left = a + (b - a) * GOLDEN_PART;
            leftValue = function(left);
        }
        else
        {
            a = left;
            left = right;
            leftValue = rightValue;
            right = b - (b - a) * GOLDEN_PART;
            rightValue = function(right);
        }
    }
    return (a + b) / 2.0;
}

// The end of the part where the function has a value, between a place in it
// and one outside.
double edgeBetween(const Function& function, double inside, double outside)
{
    for (int i = 0; i < ROOT_STEPS; ++i)
    {
        const double at = (inside + outside) / 2.0;
        if (std::isfinite(function(at)) == true)
        {
            inside = at;
        }
        else
        {
            outside = at;
        }
    }
    return inside;
}

QList<double> zeros(const Function& function, const Samples& samples)
{
    QList<double> found;
    const std::vector<double>& at = samples.at;
    const std::vector<double>& values = samples.values;
    for (size_t i = 0; i < values.size(); ++i)
    {
        const double value = values[i];
        const bool hasPrevious = i > 0;
        const bool hasNext = i + 1 < values.size();
        if (value == 0.0)
        {
            // Not where it is 0 all along.
            const bool isAlone = (hasPrevious == false || values[i - 1] != 0.0)
                && (hasNext == false || values[i + 1] != 0.0);
            if (isAlone == true)
            {
                found.append(at[i]);
            }
            continue;
        }
        if (hasPrevious == false) continue;
        const double previous = values[i - 1];
        const bool isValue = std::isfinite(value);
        const bool wasValue = std::isfinite(previous);
        if (isValue != wasValue)
        {
            // As at the ends of sqrt(9 - x^2).
            const double edge = isValue == true ? edgeBetween(function, at[i], at[i - 1])
                                                : edgeBetween(function, at[i - 1], at[i]);
            if (std::abs(function(edge)) <= std::abs(isValue == true ? value : previous) * ROOT_REMAINS)
            {
                found.append(edge);
            }
            continue;
        }
        if (isValue == false || previous == 0.0) continue;
        if ((value < 0.0) != (previous < 0.0))
        {
            const std::optional<double> root = rootBetween(function, at[i - 1], at[i]);
            if (root.has_value() == true)
            {
                found.append(*root);
            }
            continue;
        }
        // Closest to 0 here, without getting past it?
        if (hasNext == false || std::isfinite(values[i + 1]) == false) continue;
        const double next = values[i + 1];
        const bool isDip = std::abs(value) <= std::abs(previous) && std::abs(value) < std::abs(next)
            && (next < 0.0) == (value < 0.0);
        if (isDip == false) continue;
        const Function distance = [&function](const double x) { return std::abs(function(x)); };
        const double lowest = lowestBetween(distance, at[i - 1], at[i + 1]);
        if (distance(lowest) <= std::max(std::abs(previous), std::abs(next)) * TOUCH_REMAINS)
        {
            found.append(lowest);
        }
    }
    return found;
}

// The places where the function is lowest; highest with `sign` -1.
QList<double> lowestPlaces(const Function& function, const Samples& samples, const double sign)
{
    QList<double> found;
    const Function flipped = [&function, sign](const double x) { return sign * function(x); };
    const size_t count = samples.values.size();
    const double pixel = count > 1 ? samples.at[1] - samples.at[0] : 0.0;
    for (size_t i = 1; i + 1 < count; ++i)
    {
        const double value = sign * samples.values[i];
        const double before = sign * samples.values[i - 1];
        if (std::isfinite(value) == false || std::isfinite(before) == false || value >= before) continue;
        size_t next = i + 1;
        while (next < count && sign * samples.values[next] == value)
        {
            ++next;
        }
        if (next == count || next - i > MAX_FLAT) continue;
        const double after = sign * samples.values[next];
        if (std::isfinite(after) == false || after <= value) continue;
        const double depth = std::min(before, after) - value;
        if (depth <= std::abs(value) * ROUNDING) continue;

        const double lowest = lowestBetween(flipped, samples.at[i - 1], samples.at[next]);
        const double bottom = flipped(lowest);
        const double rim = std::max(before, after);
        if (std::isfinite(bottom) == false || value - bottom > (rim - value) * POLE_RISE) continue;
        const double beside = std::max(flipped(lowest - pixel * JUMP_DISTANCE),
                                       flipped(lowest + pixel * JUMP_DISTANCE));
        if (std::isfinite(beside) == false || beside - bottom > (rim - bottom) * JUMP_REMAINS) continue;
        found.append(lowest);
    }
    return found;
}

// Finds a place where two relations are 0, near `start`. `pixel` is the size of
// a pixel in the graph.
std::optional<QPointF> solve(const Relation& first, const Relation& second, const QPointF& start, const QSizeF& pixel)
{
    const double stepX = pixel.width() * DERIVATIVE_STEP;
    const double stepY = pixel.height() * DERIVATIVE_STEP;
    QPointF at = start;
    for (int i = 0; i < NEWTON_STEPS; ++i)
    {
        const double a = first(at.x(), at.y());
        const double b = second(at.x(), at.y());
        const double ax = (first(at.x() + stepX, at.y()) - first(at.x() - stepX, at.y())) / (2.0 * stepX);
        const double ay = (first(at.x(), at.y() + stepY) - first(at.x(), at.y() - stepY)) / (2.0 * stepY);
        const double bx = (second(at.x() + stepX, at.y()) - second(at.x() - stepX, at.y())) / (2.0 * stepX);
        const double by = (second(at.x(), at.y() + stepY) - second(at.x(), at.y() - stepY)) / (2.0 * stepY);
        const double determinant = ax * by - ay * bx;
        if (std::isfinite(determinant) == false
            || std::abs(determinant) <= (std::abs(ax * by) + std::abs(ay * bx)) * SINGULAR)
        {
            return std::nullopt;
        }
        const QPointF move((b * ay - a * by) / determinant, (a * bx - b * ax) / determinant);
        at += move;
        const QPointF drift = at - start;
        if (std::isfinite(at.x()) == false || std::isfinite(at.y()) == false
            || std::abs(drift.x()) > pixel.width() * MAX_DRIFT || std::abs(drift.y()) > pixel.height() * MAX_DRIFT)
        {
            return std::nullopt;
        }
        if (std::abs(move.x()) <= pixel.width() * NEWTON_DONE && std::abs(move.y()) <= pixel.height() * NEWTON_DONE)
        {
            break;
        }
    }
    // Close to it at least, when rounding errors keep it moving.
    const double left = std::abs(first(at.x(), at.y()));
    const double around = std::abs(first(at.x() + pixel.width(), at.y()))
        + std::abs(first(at.x(), at.y() + pixel.height()));
    if (left > around * ROOT_REMAINS)
    {
        return std::nullopt;
    }
    return at;
}

// The highest and lowest points of a curve that is no function of x: where the
// relation does not change to the left and right.
void addExtremes(const CurveShape& shape, const QSizeF& pixel, const int curve, QList<KeyPoint>* points)
{
    const double step = pixel.width() * DERIVATIVE_STEP;
    const double stepUp = pixel.height() * DERIVATIVE_STEP;
    const Relation slope = [&shape, step](const double x, const double y)
    {
        return (shape.relation(x + step, y) - shape.relation(x - step, y)) / (2.0 * step);
    };
    for (const Polyline& line : shape.lines)
    {
        const bool isClosed = line.size() > 2 && line.constFirst() == line.constLast();
        for (qsizetype i = 0; i + 1 < line.size(); ++i)
        {
            if (i == 0 && isClosed == false) continue;
            const double before = line.at(i == 0 ? line.size() - 2 : i - 1).y();
            const double here = line.at(i).y();
            const double after = line.at(i + 1).y();
            if ((here - before) * (after - here) > 0.0) continue;
            const std::optional<QPointF> found = solve(shape.relation, slope, line.at(i), pixel);
            if (found.has_value() == false) continue;
            // Which way the curve bends there.
            const double x = found->x();
            const double y = found->y();
            const double up = shape.relation(x, y + stepUp) - shape.relation(x, y - stepUp);
            const double bend = slope(x + pixel.width(), y) - slope(x - pixel.width(), y);
            if (up == 0.0 || bend == 0.0) continue;
            points->append({*found, -bend / up < 0.0 ? Kind::Maximum : Kind::Minimum, curve});
        }
    }
}

struct Segment
{
    QPointF from;
    QPointF to;
};

// Where two straight lines cross.
std::optional<QPointF> crossing(const Segment& a, const Segment& b)
{
    const QPointF alongA = a.to - a.from;
    const QPointF alongB = b.to - b.from;
    const QPointF between = b.from - a.from;
    const double cross = alongA.x() * alongB.y() - alongA.y() * alongB.x();
    if (cross == 0.0)
    {
        return std::nullopt;
    }
    const double onA = (between.x() * alongB.y() - between.y() * alongB.x()) / cross;
    const double onB = (between.x() * alongA.y() - between.y() * alongA.x()) / cross;
    if (onA < 0.0 || onA > 1.0 || onB < 0.0 || onB > 1.0)
    {
        return std::nullopt;
    }
    return a.from + alongA * onA;
}

// The segments of lines, by the squares they pass through.
QHash<QPoint, QList<Segment>> buckets(const QList<Polyline>& lines, const QSizeF& bucket)
{
    QHash<QPoint, QList<Segment>> result;
    for (const Polyline& line : lines)
    {
        for (qsizetype i = 1; i < line.size(); ++i)
        {
            const Segment segment{line.at(i - 1), line.at(i)};
            const auto cell = [](const double value, const double size)
            {
                return static_cast<int>(std::floor(value / size));
            };
            const auto [left, right] = std::minmax({cell(segment.from.x(), bucket.width()),
                                                    cell(segment.to.x(), bucket.width())});
            const auto [top, bottom] = std::minmax({cell(segment.from.y(), bucket.height()),
                                                    cell(segment.to.y(), bucket.height())});
            for (int x = left; x <= right; ++x)
            {
                for (int y = top; y <= bottom; ++y)
                {
                    result[QPoint(x, y)].append(segment);
                }
            }
        }
    }
    return result;
}

qsizetype segmentCount(const QList<Polyline>& lines)
{
    qsizetype count = 0;
    for (const Polyline& line : lines)
    {
        count += line.size();
    }
    return count;
}

// The intersections of two curves that are both no functions of x.
void addCrossings(const CurveShape& a, const CurveShape& b, const QRectF& view, const QSizeF& pixel, const int curve,
                  QList<KeyPoint>* points)
{
    if (segmentCount(a.lines) > MAX_SEGMENTS || segmentCount(b.lines) > MAX_SEGMENTS) return;
    // Counted from the view's corner: far from 0 there are too many squares.
    const auto moved = [&view](const QList<Polyline>& lines)
    {
        QList<Polyline> result;
        for (const Polyline& line : lines)
        {
            Polyline copy;
            for (const QPointF& point : line)
            {
                copy.append(point - view.topLeft());
            }
            result.append(copy);
        }
        return result;
    };
    const QSizeF bucket = pixel * BUCKET_PIXELS;
    const QHash<QPoint, QList<Segment>> ofA = buckets(moved(a.lines), bucket);
    const QHash<QPoint, QList<Segment>> ofB = buckets(moved(b.lines), bucket);
    for (auto it = ofA.cbegin(); it != ofA.cend(); ++it)
    {
        const auto others = ofB.constFind(it.key());
        if (others == ofB.cend()) continue;
        for (const Segment& segment : it.value())
        {
            for (const Segment& other : others.value())
            {
                const std::optional<QPointF> near = crossing(segment, other);
                if (near.has_value() == false) continue;
                const std::optional<QPointF> found = solve(a.relation, b.relation, *near + view.topLeft(), pixel);
                if (found.has_value() == true)
                {
                    points->append({*found, Kind::Intersection, curve});
                }
            }
        }
    }
}
} // namespace

namespace GraphMath
{
QList<KeyPoint> keyPoints(const QList<CurveShape>& curves, const QRectF& view, const QSize& size)
{
    if (size.isEmpty() == true || view.isEmpty() == true)
    {
        return {};
    }
    const QSizeF pixel(view.width() / size.width(), view.height() / size.height());
    const bool showsXAxis = view.top() <= 0.0 && view.bottom() >= 0.0;
    const bool showsYAxis = view.left() <= 0.0 && view.right() >= 0.0;

    QList<KeyPoint> points;
    QList<Samples> samples;
    for (int i = 0; i < curves.size(); ++i)
    {
        const CurveShape& shape = curves.at(i);
        if (shape.function != nullptr)
        {
            samples.append(sample(shape.function, view.left(), view.right(), size.width()));
            for (const double x : showsXAxis == true ? zeros(shape.function, samples.constLast()) : QList<double>())
            {
                points.append({QPointF(x, 0.0), Kind::Zero, i});
            }
            for (const auto& [kind, sign] : {std::pair(Kind::Minimum, 1.0), std::pair(Kind::Maximum, -1.0)})
            {
                for (const double x : lowestPlaces(shape.function, samples.constLast(), sign))
                {
                    points.append({QPointF(x, shape.function(x)), kind, i});
                }
            }
            if (showsYAxis == true)
            {
                points.append({QPointF(0.0, shape.function(0.0)), Kind::YIntercept, i});
            }
            continue;
        }
        samples.append(Samples());
        if (showsXAxis == true)
        {
            const Function onAxis = [&shape](const double x) { return shape.relation(x, 0.0); };
            for (const double x : zeros(onAxis, sample(onAxis, view.left(), view.right(), size.width())))
            {
                points.append({QPointF(x, 0.0), Kind::Zero, i});
            }
        }
        if (showsYAxis == true)
        {
            const Function onAxis = [&shape](const double y) { return shape.relation(0.0, y); };
            for (const double y : zeros(onAxis, sample(onAxis, view.top(), view.bottom(), size.height())))
            {
                points.append({QPointF(0.0, y), Kind::YIntercept, i});
            }
        }
        if (segmentCount(shape.lines) <= MAX_SEGMENTS)
        {
            addExtremes(shape, pixel, i, &points);
        }
    }

    for (int i = 0; i < curves.size(); ++i)
    {
        for (int k = i + 1; k < curves.size(); ++k)
        {
            const Function& first = curves.at(i).function;
            const Function& second = curves.at(k).function;
            if (first == nullptr && second == nullptr)
            {
                addCrossings(curves.at(i), curves.at(k), view, pixel, i, &points);
                continue;
            }
            const Function& function = first != nullptr ? first : second;
            Function difference;
            Samples values;
            if (first != nullptr && second != nullptr)
            {
                difference = [&first, &second](const double x) { return first(x) - second(x); };
                values = samples.at(i);
                for (size_t at = 0; at < values.values.size(); ++at)
                {
                    values.values[at] -= samples.at(k).values[at];
                }
            }
            else
            {
                const Relation& relation = first != nullptr ? curves.at(k).relation : curves.at(i).relation;
                difference = [&function, &relation](const double x) { return relation(x, function(x)); };
                values = sample(difference, view.left(), view.right(), size.width());
            }
            for (const double x : zeros(difference, values))
            {
                points.append({QPointF(x, function(x)), Kind::Intersection, i});
            }
        }
    }

    // Only what can be seen, and of points at one place the most telling one.
    points.removeIf([&view](const KeyPoint& point)
    {
        const QPointF& at = point.point;
        return std::isfinite(at.y()) == false || at.x() < view.left() || at.x() > view.right() || at.y() < view.top()
            || at.y() > view.bottom();
    });
    QHash<std::pair<int, int>, int> counts;
    for (const KeyPoint& point : std::as_const(points))
    {
        ++counts[{point.curve, static_cast<int>(point.kind)}];
    }
    const double most = size.width() / PIXELS_PER_POINT;
    points.removeIf([&counts, most](const KeyPoint& point)
    {
        return counts.value({point.curve, static_cast<int>(point.kind)}) > most;
    });
    std::ranges::stable_sort(points, {}, &KeyPoint::kind);
    QList<KeyPoint> result;
    for (const KeyPoint& point : std::as_const(points))
    {
        const bool isTaken = std::ranges::any_of(result, [&point, &pixel](const KeyPoint& other)
        {
            const QPointF distance = other.point - point.point;
            return std::abs(distance.x()) < pixel.width() * SAME_PLACE
                && std::abs(distance.y()) < pixel.height() * SAME_PLACE;
        });
        if (isTaken == false)
        {
            result.append(point);
        }
    }
    return result;
}
} // namespace GraphMath
