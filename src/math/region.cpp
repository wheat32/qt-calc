#include "region.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
using GraphMath::Polyline;

// The picture is made of cells this many pixels wide and high.
constexpr int CELL_PIXELS = 4;
// A pixel at the edge is looked at in this many places across and down.
constexpr int SAMPLES = 2;
constexpr int FULL = 255;
// Lines are walked along in steps of this part of a cell.
constexpr double WALK_STEP = 0.5;
// How close to a cell, in cells, a line has to be to matter there.
constexpr double REACH = 0.3;

// Which cells need a closer look.
class CellMap
{
public:
    CellMap(const int columns, const int rows)
        : m_columns(columns), m_rows(rows), m_marks(static_cast<size_t>(columns) * static_cast<size_t>(rows), false)
    {
    }

    void mark(const int column, const int row)
    {
        if (column < 0 || row < 0 || column >= m_columns || row >= m_rows) return;
        m_marks[indexOf(column, row)] = true;
    }

    [[nodiscard]] bool isMarked(const int column, const int row) const { return m_marks[indexOf(column, row)]; }

    // Marks the cells along a straight line between two places, in cells.
    void markLine(const QPointF& from, const QPointF& to)
    {
        // Only the part inside: a steep curve ends far outside of the view.
        double start = 0.0;
        double end = 1.0;
        const QPointF way = to - from;
        const auto clip = [&start, &end](const double at, const double along, const double limit)
        {
            if (along == 0.0)
            {
                end = at < -1.0 || at > limit + 1.0 ? -1.0 : end;
                return;
            }
            const double first = (-1.0 - at) / along;
            const double second = (limit + 1.0 - at) / along;
            start = std::max(start, std::min(first, second));
            end = std::min(end, std::max(first, second));
        };
        clip(from.x(), way.x(), m_columns);
        clip(from.y(), way.y(), m_rows);
        if (start > end) return;
        const double length = std::max(std::abs(way.x()), std::abs(way.y())) * (end - start);
        const int steps = static_cast<int>(std::ceil(length / WALK_STEP)) + 1;
        for (int i = 0; i <= steps; ++i)
        {
            const QPointF place = from + way * (start + (end - start) * i / steps);
            for (const double x : {place.x() - REACH, place.x() + REACH})
            {
                for (const double y : {place.y() - REACH, place.y() + REACH})
                {
                    mark(static_cast<int>(std::floor(x)), static_cast<int>(std::floor(y)));
                }
            }
        }
    }

private:
    [[nodiscard]] size_t indexOf(const int column, const int row) const
    {
        return static_cast<size_t>(row) * static_cast<size_t>(m_columns) + static_cast<size_t>(column);
    }

    int m_columns;
    int m_rows;
    std::vector<bool> m_marks;
};
} // namespace

namespace GraphMath
{
QImage region(const Condition& condition, const QRectF& view, const QSize& size, const QList<Polyline>& edges)
{
    QImage image(size, QImage::Format_Alpha8);
    if (image.isNull() == true)
    {
        return image;
    }
    image.fill(0);
    const double pixelWidth = view.width() / size.width();
    const double pixelHeight = view.height() / size.height();
    // Of a place in the picture, in pixels from its top left corner.
    const auto isTrue = [&condition, &view, pixelWidth, pixelHeight](const double x, const double y)
    {
        return condition(view.left() + x * pixelWidth, view.bottom() - y * pixelHeight);
    };

    const int columns = (size.width() + CELL_PIXELS - 1) / CELL_PIXELS;
    const int rows = (size.height() + CELL_PIXELS - 1) / CELL_PIXELS;
    CellMap map(columns, rows);
    const auto toCell = [&view, pixelWidth, pixelHeight](const QPointF& point)
    {
        return QPointF((point.x() - view.left()) / pixelWidth, (view.bottom() - point.y()) / pixelHeight) / CELL_PIXELS;
    };
    for (const Polyline& line : edges)
    {
        for (qsizetype i = 1; i < line.size(); ++i)
        {
            map.markLine(toCell(line.at(i - 1)), toCell(line.at(i)));
        }
    }

    // The corners of a row of cells, and of the one above it.
    std::vector<bool> above(static_cast<size_t>(columns) + 1);
    std::vector<bool> below(static_cast<size_t>(columns) + 1);
    const auto readCorners = [&isTrue, columns](std::vector<bool>& corners, const int row)
    {
        for (int column = 0; column <= columns; ++column)
        {
            corners[static_cast<size_t>(column)] = isTrue(column * CELL_PIXELS, row * CELL_PIXELS);
        }
    };
    readCorners(above, 0);
    for (int row = 0; row < rows; ++row)
    {
        readCorners(below, row + 1);
        const int top = row * CELL_PIXELS;
        const int bottom = std::min(top + CELL_PIXELS, size.height());
        for (int column = 0; column < columns; ++column)
        {
            const size_t at = static_cast<size_t>(column);
            const int left = column * CELL_PIXELS;
            const int right = std::min(left + CELL_PIXELS, size.width());
            const bool corner = above[at];
            const bool isEven = map.isMarked(column, row) == false && above[at + 1] == corner && below[at] == corner
                && below[at + 1] == corner;
            if (isEven == true && corner == false) continue;
            for (int y = top; y < bottom; ++y)
            {
                uchar* pixels = image.scanLine(y);
                if (isEven == true)
                {
                    std::fill(pixels + left, pixels + right, static_cast<uchar>(FULL));
                    continue;
                }
                for (int x = left; x < right; ++x)
                {
                    int found = 0;
                    for (int sample = 0; sample < SAMPLES * SAMPLES; ++sample)
                    {
                        const double across = (sample % SAMPLES + 0.5) / SAMPLES;
                        const double down = (sample / SAMPLES + 0.5) / SAMPLES;
                        found += isTrue(x + across, y + down) == true ? 1 : 0;
                    }
                    pixels[x] = static_cast<uchar>(FULL * found / (SAMPLES * SAMPLES));
                }
            }
        }
        std::swap(above, below);
    }
    return image;
}
} // namespace GraphMath
