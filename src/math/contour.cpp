#include "contour.h"

#include <QLineF>

#include <algorithm>
#include <bit>
#include <cmath>
#include <limits>
#include <optional>
#include <vector>

// The curve is looked for in a grid of cells: first where it crosses the lines
// of the grid, then which of the crossings around a cell belong together. Two
// parts of a curve can be closer together than the grid lines, so a change of
// sign from one corner of a cell to the next is not enough to find them all.

namespace
{
using GraphMath::Function;
using GraphMath::Polyline;
using GraphMath::Relation;

// Cells around the view, so that those at its border have neighbors too.
constexpr int EXTRA_CELLS = 3;
// How far outside of the view the grid starts, in cells. Not a round number:
// what is typed often has its curve right on an axis, and there a grid line on
// top of the curve would show nothing.
constexpr double GRID_OFFSET = 1.381966;
// Near the curve a cell's edge is looked at in this many parts.
constexpr int FINE_STEPS = 8;
// Halving a part this often finds the curve in it.
constexpr int ROOT_STEPS = 8;
// More than this part of the difference is left where the value jumps over 0.
constexpr double JUMP_REMAINS = 0.5;
// Of the longer side, where to look next for the bottom of a dip.
constexpr double GOLDEN_PART = 0.381966;
constexpr int DIP_STEPS = 40;
// The bottom is known well enough at this part of the dip's width ...
constexpr double DIP_WIDTH = 1e-3;
// ... and it is 0 when no more than this part of the value around it is left.
constexpr double DIP_REMAINS = 2e-3;
// The value does not get to 0 when it is this flat around the bottom.
constexpr double FLAT = 1.1;
// What is closer together than this part of a cell is in the same place.
constexpr double TOLERANCE = 1e-3;
// A cell where parts of the curve meet is traced again in this many cells.
constexpr int MEETING_CELLS = 4;
// How often the relation is calculated near the curve, for each corner of the
// grid. What needs more is a pattern that fills the view, and a closer look at
// all of it would only be slow.
constexpr qsizetype LOOKS_PER_CORNER = 8;

// The relation along a grid line: a place, and the value there.
struct Sample
{
    double at;
    double value;
};

// Where the curve crosses a grid line, and which cell along the line that is.
struct Root
{
    int cell;
    double at;
};

// 0 counts as positive for all cells, so that neighbors agree about it.
bool sameSign(const double a, const double b)
{
    return (a < 0.0) == (b < 0.0);
}

bool changesSign(const double a, const double b)
{
    return sameSign(a, b) == false && std::isfinite(a) == true && std::isfinite(b) == true;
}

// Where a straight line between two samples with different signs is 0.
double zeroBetween(const Sample& a, const Sample& b)
{
    return a.at + (b.at - a.at) * (a.value / (a.value - b.value));
}

// The place between two samples with different signs where the value is 0, if
// it does not jump over 0 there, as 1/x does.
std::optional<double> rootBetween(const Function& function, Sample a, Sample b)
{
    const double before = std::max(std::abs(a.value), std::abs(b.value));
    for (int i = 0; i < ROOT_STEPS; ++i)
    {
        const double at = (a.at + b.at) / 2.0;
        const Sample middle{at, function(at)};
        if (std::isfinite(middle.value) == false)
        {
            return std::nullopt;
        }
        if (sameSign(middle.value, a.value) == true)
        {
            a = middle;
        }
        else
        {
            b = middle;
        }
    }
    if (std::max(std::abs(a.value), std::abs(b.value)) > before * JUMP_REMAINS)
    {
        return std::nullopt;
    }
    return zeroBetween(a, b);
}

// Whether the value is closest to 0 at the second of three places, without a
// change of sign. The curve can be hidden between them only then.
bool isDip(const double left, const double middle, const double right)
{
    return std::abs(middle) < std::abs(left) && std::abs(middle) <= std::abs(right) && sameSign(left, middle) == true
        && sameSign(middle, right) == true && std::isfinite(left) == true && std::isfinite(right) == true;
}

// The bottom of a dip, when the value gets to 0 there: a place beyond 0, or the
// place where it only touches 0.
std::optional<Sample> bottomOfDip(const Function& function, Sample left, Sample middle, Sample right)
{
    const double around = std::max(std::abs(left.value), std::abs(right.value));
    const double width = right.at - left.at;
    for (int i = 0; i < DIP_STEPS && right.at - left.at > width * DIP_WIDTH; ++i)
    {
        if (std::max(std::abs(left.value), std::abs(right.value)) < std::abs(middle.value) * FLAT)
        {
            return std::nullopt;
        }
        const bool toTheLeft = middle.at - left.at > right.at - middle.at;
        const double side = toTheLeft == true ? left.at - middle.at : right.at - middle.at;
        const double at = middle.at + side * GOLDEN_PART;
        const Sample sample{at, function(at)};
        if (std::isfinite(sample.value) == false)
        {
            return std::nullopt;
        }
        if (sameSign(sample.value, middle.value) == false)
        {
            return sample;
        }
        // The closer one of the two is the new middle, the other one its border.
        const bool closer = std::abs(sample.value) < std::abs(middle.value);
        const Sample border = closer == true ? middle : sample;
        if (closer == toTheLeft)
        {
            right = border;
        }
        else
        {
            left = border;
        }
        if (closer == true)
        {
            middle = sample;
        }
    }
    if (std::abs(middle.value) > around * DIP_REMAINS)
    {
        return std::nullopt;
    }
    return middle;
}

// The corners of a grid line, and between those near the curve more samples.
// `cells` gets the cell that follows each sample. Empty when the curve is
// nowhere near the line.
std::vector<Sample> samplesAlong(const Function& function, const std::vector<Sample>& corners, std::vector<int>* cells)
{
    const int count = static_cast<int>(corners.size()) - 1;
    std::vector<int> nearCurve;
    const auto lookCloser = [&nearCurve, count](const int from, const int to)
    {
        for (int cell = std::max(from, nearCurve.empty() == true ? 0 : nearCurve.back() + 1);
             cell <= std::min(to, count - 1); ++cell)
        {
            nearCurve.push_back(cell);
        }
    };
    for (int i = 0; i < count; ++i)
    {
        const double value = corners[i].value;
        const double next = corners[i + 1].value;
        // Also at the end of the area where the relation has a value.
        if (changesSign(value, next) == true || std::isfinite(value) != std::isfinite(next))
        {
            lookCloser(i - 1, i + 1);
        }
        else if (i > 0 && isDip(corners[i - 1].value, value, next) == true
                 && bottomOfDip(function, corners[i - 1], corners[i], corners[i + 1]).has_value() == true)
        {
            lookCloser(i - 1, i);
        }
    }
    std::vector<Sample> samples;
    if (nearCurve.empty() == true) return samples;

    size_t nextNear = 0;
    for (int i = 0; i <= count; ++i)
    {
        samples.push_back(corners[i]);
        cells->push_back(i);
        if (nextNear == nearCurve.size() || nearCurve[nextNear] != i) continue;
        ++nextNear;
        const double width = corners[i + 1].at - corners[i].at;
        for (int step = 1; step < FINE_STEPS; ++step)
        {
            const double at = corners[i].at + width * step / FINE_STEPS;
            samples.push_back({at, function(at)});
            cells->push_back(i);
        }
    }
    return samples;
}

// All places where the curve crosses or touches a grid line.
std::vector<Root> rootsAlong(const Function& function, const std::vector<Sample>& corners)
{
    std::vector<Root> roots;
    std::vector<int> cells;
    const std::vector<Sample> samples = samplesAlong(function, corners, &cells);
    const auto addRoot = [&roots](const int cell, const std::optional<double>& at)
    {
        if (at.has_value() == true)
        {
            roots.push_back({cell, *at});
        }
    };
    for (size_t i = 0; i + 1 < samples.size(); ++i)
    {
        const Sample& sample = samples[i];
        const Sample& next = samples[i + 1];
        if (changesSign(sample.value, next.value) == true)
        {
            addRoot(cells[i], rootBetween(function, sample, next));
            continue;
        }
        if (i == 0 || isDip(samples[i - 1].value, sample.value, next.value) == false) continue;
        const Sample& previous = samples[i - 1];
        const std::optional<Sample> bottom = bottomOfDip(function, previous, sample, next);
        if (bottom.has_value() == false) continue;
        const bool before = bottom->at < sample.at;
        const int cell = before == true ? cells[i - 1] : cells[i];
        const double tolerance = (corners[cell + 1].at - corners[cell].at) * TOLERANCE;
        if (sameSign(bottom->value, sample.value) == false)
        {
            const std::optional<double> first = rootBetween(function, before == true ? previous : sample, *bottom);
            const std::optional<double> second = rootBetween(function, *bottom, before == true ? sample : next);
            // As close as that it is one place, with the value a little beyond
            // 0 only because it is not exact.
            if (first.has_value() == false || second.has_value() == false || *second - *first > tolerance)
            {
                addRoot(cell, first);
                addRoot(cell, second);
                continue;
            }
        }
        const int last = static_cast<int>(corners.size()) - 2;
        for (int touched = std::max(0, cell - 1); touched <= std::min(cell + 1, last); ++touched)
        {
            if (bottom->at >= corners[touched].at - tolerance && bottom->at <= corners[touched + 1].at + tolerance)
            {
                roots.push_back({touched, bottom->at});
            }
        }
    }
    return roots;
}

// The same with a single look at the corners.
std::vector<Root> roughRootsAlong(const std::vector<Sample>& corners)
{
    std::vector<Root> roots;
    for (size_t i = 0; i + 1 < corners.size(); ++i)
    {
        if (changesSign(corners[i].value, corners[i + 1].value) == true)
        {
            roots.push_back({static_cast<int>(i), zeroBetween(corners[i], corners[i + 1])});
        }
    }
    return roots;
}

// ---------------------------------------------------------------------------
// Tracer - follows the curve through the cells of one grid.
// ---------------------------------------------------------------------------
class Tracer
{
public:
    // `whole` is whether this is the grid of the whole view, and not one of a
    // cell where parts of the curve meet.
    Tracer(const Relation& relation, const QRectF& view, int columns, int rows, bool whole);

    [[nodiscard]] QList<Polyline> trace();
    // How often the relation was calculated near the curve.
    [[nodiscard]] qsizetype looks() const { return m_looks; }

private:
    // The edges of a cell.
    enum Edge { LeftEdge = 1, RightEdge = 2, TopEdge = 4, BottomEdge = 8 };

    static constexpr int NONE = -1;

    // Where the curve goes through the edge between two cells, and the
    // crossings that it goes on to in both of them.
    struct Crossing
    {
        QPointF place;
        int next = NONE;
        int previous = NONE;
    };

    // That a crossing is on an edge of a cell.
    struct Entry
    {
        int cell;
        int crossing;
        Edge edge;
    };

    [[nodiscard]] double columnAt(const int column) const { return m_origin.x() + column * m_cell.width(); }
    [[nodiscard]] double rowAt(const int row) const { return m_origin.y() + row * m_cell.height(); }
    [[nodiscard]] int cellAt(const int column, const int row) const { return row * m_columns + column; }

    void calculateCorners();
    // Whether this did not take too many looks.
    bool findCrossings(bool rough);
    void addCrossing(const QPointF& place, int column, int row, bool downward);
    void connectCrossings(std::vector<int> crossings);
    [[nodiscard]] bool samePlace(int first, int second) const;
    void link(int first, int second);
    [[nodiscard]] QList<Polyline> chains();

    const Relation& m_relation;
    int m_columns;
    int m_rows;
    QSizeF m_cell;
    QPointF m_origin;
    bool m_whole;
    qsizetype m_looks = 0;
    std::vector<double> m_values; // at the corners, row by row
    std::vector<Crossing> m_crossings;
    std::vector<Entry> m_entries;
};

Tracer::Tracer(const Relation& relation, const QRectF& view, const int columns, const int rows, const bool whole)
    : m_relation(relation), m_columns(columns + EXTRA_CELLS), m_rows(rows + EXTRA_CELLS),
      m_cell(view.width() / columns, view.height() / rows),
      m_origin(view.left() - GRID_OFFSET * m_cell.width(), view.top() - GRID_OFFSET * m_cell.height()), m_whole(whole)
{
}

void Tracer::calculateCorners()
{
    m_values.reserve(static_cast<size_t>(m_columns + 1) * (m_rows + 1));
    for (int row = 0; row <= m_rows; ++row)
    {
        const double y = rowAt(row);
        for (int column = 0; column <= m_columns; ++column)
        {
            m_values.push_back(m_relation(columnAt(column), y));
        }
    }
}

void Tracer::addCrossing(const QPointF& place, const int column, const int row, const bool downward)
{
    const int crossing = static_cast<int>(m_crossings.size());
    m_crossings.push_back({place});
    // The cell after the grid line, and the one before it.
    if (column < m_columns && row < m_rows)
    {
        m_entries.push_back({cellAt(column, row), crossing, downward == true ? LeftEdge : TopEdge});
    }
    if (downward == true && column > 0)
    {
        m_entries.push_back({cellAt(column - 1, row), crossing, RightEdge});
    }
    else if (downward == false && row > 0)
    {
        m_entries.push_back({cellAt(column, row - 1), crossing, BottomEdge});
    }
}

bool Tracer::findCrossings(const bool rough)
{
    m_crossings.clear();
    m_entries.clear();
    const qsizetype allowed = static_cast<qsizetype>(m_values.size()) * LOOKS_PER_CORNER;
    std::vector<Sample> corners;
    for (int column = 0; column <= m_columns; ++column)
    {
        const double x = columnAt(column);
        corners.clear();
        for (int row = 0; row <= m_rows; ++row)
        {
            corners.push_back({rowAt(row), m_values[static_cast<size_t>(row) * (m_columns + 1) + column]});
        }
        const Function function = [this, x](const double y)
        {
            ++m_looks;
            return m_relation(x, y);
        };
        for (const Root& root : rough == true ? roughRootsAlong(corners) : rootsAlong(function, corners))
        {
            addCrossing(QPointF(x, root.at), column, root.cell, true);
        }
        if (rough == false && m_whole == true && m_looks > allowed) return false;
    }
    for (int row = 0; row <= m_rows; ++row)
    {
        const double y = rowAt(row);
        corners.clear();
        for (int column = 0; column <= m_columns; ++column)
        {
            corners.push_back({columnAt(column), m_values[static_cast<size_t>(row) * (m_columns + 1) + column]});
        }
        const Function function = [this, y](const double x)
        {
            ++m_looks;
            return m_relation(x, y);
        };
        for (const Root& root : rough == true ? roughRootsAlong(corners) : rootsAlong(function, corners))
        {
            addCrossing(QPointF(root.at, y), root.cell, row, false);
        }
        if (rough == false && m_whole == true && m_looks > allowed) return false;
    }
    return true;
}

bool Tracer::samePlace(const int first, const int second) const
{
    const QPointF distance = m_crossings[first].place - m_crossings[second].place;
    return std::abs(distance.x()) < m_cell.width() * TOLERANCE && std::abs(distance.y()) < m_cell.height() * TOLERANCE;
}

void Tracer::link(const int first, const int second)
{
    for (const auto& [from, to] : {std::pair(first, second), std::pair(second, first)})
    {
        Crossing& crossing = m_crossings[from];
        (crossing.next == NONE ? crossing.next : crossing.previous) = to;
    }
}

// Connects the crossings around a cell. In the middle of a line that follows
// the curve the value is nearly 0.
void Tracer::connectCrossings(std::vector<int> crossings)
{
    while (crossings.size() > 2)
    {
        double best = std::numeric_limits<double>::infinity();
        size_t first = 0;
        size_t second = 0;
        for (size_t i = 0; i < crossings.size(); ++i)
        {
            for (size_t j = i + 1; j < crossings.size(); ++j)
            {
                const QLineF line(m_crossings[crossings[i]].place, m_crossings[crossings[j]].place);
                // Between two parts of the curve that are close together the
                // value is small as well, by the square of their distance.
                const double square = line.dx() * line.dx() + line.dy() * line.dy();
                const double error = std::abs(m_relation(line.center().x(), line.center().y())) / square;
                if (error < best)
                {
                    best = error;
                    first = i;
                    second = j;
                }
            }
        }
        if (first == second) return;
        link(crossings[first], crossings[second]);
        crossings.erase(crossings.begin() + static_cast<std::ptrdiff_t>(second));
        crossings.erase(crossings.begin() + static_cast<std::ptrdiff_t>(first));
    }
    if (crossings.size() == 2)
    {
        link(crossings.front(), crossings.back());
    }
}

// The linked crossings, one after another.
QList<Polyline> Tracer::chains()
{
    QList<Polyline> lines;
    std::vector<bool> done(m_crossings.size(), false);
    const auto follow = [this, &lines, &done](const int start)
    {
        Polyline line;
        int before = NONE;
        int current = start;
        while (current != NONE && done[current] == false)
        {
            done[current] = true;
            const Crossing& crossing = m_crossings[current];
            line.append(crossing.place);
            const int following = crossing.next == before ? crossing.previous : crossing.next;
            before = current;
            current = following;
        }
        if (current == start && line.size() > 2)
        {
            line.append(line.constFirst());
        }
        if (line.size() > 1)
        {
            lines.append(line);
        }
    };
    // First the lines with two ends, then what is left: the closed ones.
    for (const bool closed : {false, true})
    {
        for (int i = 0; i < static_cast<int>(m_crossings.size()); ++i)
        {
            if (done[i] == false && (closed == true || m_crossings[i].previous == NONE))
            {
                follow(i);
            }
        }
    }
    return lines;
}

QList<Polyline> Tracer::trace()
{
    calculateCorners();
    bool rough = false;
    if (findCrossings(rough) == false)
    {
        rough = true;
        findCrossings(rough);
    }
    std::ranges::stable_sort(m_entries, {}, &Entry::cell);

    QList<Polyline> meetings;
    const qsizetype allowed = static_cast<qsizetype>(m_values.size()) * LOOKS_PER_CORNER;
    size_t index = 0;
    while (index < m_entries.size())
    {
        const int cell = m_entries[index].cell;
        std::vector<int> crossings;
        unsigned int edges = 0;
        for (; index < m_entries.size() && m_entries[index].cell == cell; ++index)
        {
            const int crossing = m_entries[index].crossing;
            // At a corner the curve is on two edges, but only in one place.
            const bool known = std::ranges::any_of(crossings, [this, crossing](const int other)
            {
                return samePlace(crossing, other);
            });
            if (known == false)
            {
                crossings.push_back(crossing);
                edges |= m_entries[index].edge;
            }
        }
        const int column = cell % m_columns;
        const int row = cell / m_columns;
        // The cells at the border of the grid only served their neighbors.
        if (column == 0 || row == 0 || column == m_columns - 1 || row == m_rows - 1) continue;
        const bool meeting = crossings.size() > 2 && std::popcount(edges) > 2;
        if (meeting == true && m_whole == true && rough == false && m_looks < allowed)
        {
            Tracer tracer(m_relation, QRectF(QPointF(columnAt(column), rowAt(row)), m_cell), MEETING_CELLS,
                          MEETING_CELLS, false);
            meetings.append(tracer.trace());
            m_looks += tracer.looks();
            continue;
        }
        connectCrossings(std::move(crossings));
    }
    return chains() + meetings;
}
} // namespace

namespace GraphMath
{
QList<Polyline> contour(const Relation& relation, const QRectF& view, const int columns, const int rows)
{
    return Tracer(relation, view, columns, rows, true).trace();
}
} // namespace GraphMath
