#include <QtTest/QtTest>

#include <cmath>

#include "math/contour.h"

using GraphMath::Polyline;
using GraphMath::Relation;

namespace
{
const QRectF VIEW(-10.0, -10.0, 20.0, 20.0);
constexpr int CELLS = 100;
constexpr double CELL = 0.2;

double lengthOf(const QList<Polyline>& lines)
{
    double length = 0.0;
    for (const Polyline& line : lines)
    {
        for (qsizetype i = 0; i + 1 < line.size(); ++i)
        {
            length += QLineF(line.at(i), line.at(i + 1)).length();
        }
    }
    return length;
}

// How far a point is from the nearest line.
double distanceTo(const QList<Polyline>& lines, const QPointF& point)
{
    double nearest = 1e9;
    for (const Polyline& line : lines)
    {
        for (qsizetype i = 0; i + 1 < line.size(); ++i)
        {
            const QPointF along = line.at(i + 1) - line.at(i);
            const QPointF there = point - line.at(i);
            const double square = QPointF::dotProduct(along, along);
            const double share = square > 0.0 ? qBound(0.0, QPointF::dotProduct(there, along) / square, 1.0) : 0.0;
            const QPointF rest = there - along * share;
            nearest = qMin(nearest, std::hypot(rest.x(), rest.y()));
        }
    }
    return nearest;
}
} // namespace

class TstContour : public QObject
{
    Q_OBJECT

private slots:
    void contour_ofACircle_isOneClosedLineOnIt()
    {
        const QList<Polyline> lines = GraphMath::contour(
            [](const double x, const double y) { return x * x + y * y - 9.0; }, VIEW, CELLS, CELLS);
        QCOMPARE(lines.size(), 1);
        QCOMPARE(lines.constFirst().constFirst(), lines.constFirst().constLast());
        for (const QPointF& point : lines.constFirst())
        {
            QVERIFY(std::abs(std::hypot(point.x(), point.y()) - 3.0) < 1e-4);
        }
        QVERIFY(std::abs(lengthOf(lines) - 6.0 * M_PI) < 0.02);
    }

    // y = x * y^2 is y = 0 together with y = 1/x, which get closer and closer.
    void contour_ofLinesCloseTogether_findsBothInEveryView_data()
    {
        QTest::addColumn<QPointF>("center");
        QTest::addColumn<double>("size");
        for (const double size : {4.0, 20.0, 64.0, 500.0})
        {
            for (int step = 0; step < 12; ++step)
            {
                // Moved by parts of a cell, as when the graph is dragged.
                const QPointF center(size * 0.031 * step, size / CELLS * 0.17 * step);
                QTest::addRow("size %g, step %d", size, step) << center << size;
            }
        }
    }

    void contour_ofLinesCloseTogether_findsBothInEveryView()
    {
        QFETCH(QPointF, center);
        QFETCH(double, size);
        const QRectF view(center.x() - size / 2.0, center.y() - size / 2.0, size, size);
        const double pixel = size / CELLS / 4.0;
        const QList<Polyline> lines = GraphMath::contour(
            [](const double x, const double y) { return y - x * y * y; }, view, CELLS, CELLS);
        for (int i = 0; i <= 400; ++i)
        {
            const double x = view.left() + size * i / 400.0;
            QVERIFY2(distanceTo(lines, QPointF(x, 0.0)) < pixel * 0.3, qPrintable(QString::number(x)));
            if (x != 0.0 && 1.0 / x > view.top() && 1.0 / x < view.bottom())
            {
                QVERIFY2(distanceTo(lines, QPointF(x, 1.0 / x)) < pixel, qPrintable(QString::number(x)));
            }
        }
        // Nothing is drawn where there is no curve.
        for (const Polyline& line : lines)
        {
            for (const QPointF& point : line)
            {
                const double toCurve = qMin(std::abs(point.y()), std::abs(point.y() - 1.0 / point.x()));
                const double sideways = std::abs(point.x() - 1.0 / point.y());
                QVERIFY(qMin(toCurve, sideways) < pixel * 0.1);
            }
        }
    }

    void contour_ofCrossingLines_isBothOfThem()
    {
        const QList<Polyline> axes = GraphMath::contour(
            [](const double x, const double y) { return x * y; }, VIEW, CELLS, CELLS);
        const QList<Polyline> diagonals = GraphMath::contour(
            [](const double x, const double y) { return x * x - y * y; }, VIEW, CELLS, CELLS);
        for (int i = -99; i <= 99; ++i)
        {
            const double at = i / 10.0;
            QVERIFY(distanceTo(axes, QPointF(at, 0.0)) < CELL / 20.0);
            QVERIFY(distanceTo(axes, QPointF(0.0, at)) < CELL / 20.0);
            QVERIFY(distanceTo(diagonals, QPointF(at, at)) < CELL / 20.0);
            QVERIFY(distanceTo(diagonals, QPointF(at, -at)) < CELL / 20.0);
        }
    }

    // The value touches 0 along the line, but never changes its sign.
    void contour_ofADoubleLine_findsIt()
    {
        const QList<Polyline> lines = GraphMath::contour(
            [](const double x, const double y) { return x * x - 2.0 * x * y + y * y; }, VIEW, CELLS, CELLS);
        for (int i = -99; i <= 99; ++i)
        {
            QVERIFY(distanceTo(lines, QPointF(i / 10.0, i / 10.0)) < CELL / 20.0);
        }
        // Once, and not one line on top of the other.
        const double length = lengthOf(lines);
        QVERIFY2(length < 20.0 * M_SQRT2 * 1.05, qPrintable(QString::number(length)));
    }

    void contour_atAPole_drawsNoLine()
    {
        const QList<Polyline> lines = GraphMath::contour(
            [](const double x, const double y) { return std::tan(x) - y; }, VIEW, CELLS, CELLS);
        QVERIFY(lines.isEmpty() == false);
        for (const Polyline& line : lines)
        {
            for (const QPointF& point : line)
            {
                QVERIFY(std::abs(std::tan(point.x()) - point.y()) < 0.1);
            }
        }
    }

    void contour_ofSmallCurves_findsThem()
    {
        // Smaller than a cell, wherever it is between the grid lines.
        for (int i = 0; i < 10; ++i)
        {
            const double center = 0.037 * i;
            const QList<Polyline> lines = GraphMath::contour(
                [center](const double x, const double y)
                {
                    return std::hypot(x - center, y - center) - 0.75 * CELL;
                }, VIEW, CELLS, CELLS);
            QVERIFY(lines.isEmpty() == false);
            QVERIFY(lengthOf(lines) > 2.0 * CELL);
        }
    }

    void contour_withoutACurve_isEmpty()
    {
        const Relation relations[] = {
            [](const double x, const double y) { return x * x + y * y + 1.0; },
            [](const double x, const double y) { return std::sin(x * y) - 2.0; },
            [](const double x, const double y) { return std::sqrt(-1.0 - x * x) + y; },
            [](double, double) { return 0.0; },
        };
        for (const Relation& relation : relations)
        {
            QVERIFY(GraphMath::contour(relation, VIEW, CELLS, CELLS).isEmpty());
        }
    }

    // A pattern all over the view must not take forever.
    void contour_ofAPattern_isLimited()
    {
        qint64 count = 0;
        const QList<Polyline> lines = GraphMath::contour(
            [&count](const double x, const double y)
            {
                ++count;
                return std::sin(20.0 * x * y) - 0.5;
            }, VIEW, CELLS, CELLS);
        QVERIFY(lines.isEmpty() == false);
        QVERIFY(count < 12 * CELLS * CELLS);
    }
};

QTEST_MAIN(TstContour)
#include "tst_contour.moc"
