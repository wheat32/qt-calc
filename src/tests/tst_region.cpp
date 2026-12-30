#include <QtTest/QtTest>

#include <cmath>

#include "math/contour.h"
#include "math/region.h"

namespace
{
const QRectF VIEW(-4.0, -4.0, 8.0, 8.0);
constexpr QSize SIZE(200, 200);
constexpr int FULL = 255;

// The filled part of the picture, in the units of the graph.
double areaOf(const QImage& image, const QRectF& view)
{
    double sum = 0.0;
    for (int y = 0; y < image.height(); ++y)
    {
        for (int x = 0; x < image.width(); ++x)
        {
            sum += image.constScanLine(y)[x];
        }
    }
    return sum / FULL * view.width() * view.height() / (image.width() * image.height());
}
} // namespace

class TstRegion : public QObject
{
    Q_OBJECT

private slots:
    void region_ofACircle_isItsInside()
    {
        const auto circle = [](const double x, const double y) { return x * x + y * y - 9.0; };
        const QList<GraphMath::Polyline> edge = GraphMath::contour(circle, VIEW, 50, 50);
        const QImage image = GraphMath::region([&circle](const double x, const double y) { return circle(x, y) < 0.0; },
                                               VIEW, SIZE, edge);
        QCOMPARE(image.size(), SIZE);
        QCOMPARE(int(image.constScanLine(100)[100]), FULL);
        QCOMPARE(int(image.constScanLine(5)[5]), 0);
        QVERIFY(std::abs(areaOf(image, VIEW) - 9.0 * M_PI) < 0.02);
    }

    void region_growsUpward()
    {
        const QImage image = GraphMath::region([](const double, const double y) { return y > 0.0; }, VIEW, SIZE, {});
        QCOMPARE(int(image.constScanLine(0)[50]), FULL);
        QCOMPARE(int(image.constScanLine(199)[50]), 0);
        QVERIFY(std::abs(areaOf(image, VIEW) - 32.0) < 0.1);
    }

    void region_thinnerThanACell_isFoundAlongItsEdges()
    {
        // A band about half a pixel high, which touches no corner of a cell. Its
        // edges are not at 1.05 and 1.03, where pixels are looked at: rounding,
        // which differs between processors, would decide whether those are in it.
        const double top = 1.054;
        const double bottom = 1.032;
        const QList<GraphMath::Polyline> edges = {{QPointF(-4.0, top), QPointF(4.0, top)},
                                                  {QPointF(-4.0, bottom), QPointF(4.0, bottom)}};
        const QImage image = GraphMath::region([top, bottom](const double, const double y)
        {
            return y < top && y > bottom;
        }, VIEW, SIZE, edges);
        // Half of a row of pixels, 0.04 high and 8 wide.
        QVERIFY(std::abs(areaOf(image, VIEW) - 0.16) < 0.005);
    }

    void region_withEdgesFarOutside_staysFast()
    {
        const QList<GraphMath::Polyline> edges = {{QPointF(0.01, -1e12), QPointF(0.02, 1e12)}};
        const QImage image = GraphMath::region([](const double x, const double) { return x > 0.015; }, VIEW, SIZE,
                                               edges);
        QVERIFY(std::abs(areaOf(image, VIEW) - 32.0) < 0.2);
    }

    void region_withoutAValue_isEmpty()
    {
        const QImage image = GraphMath::region([](const double x, const double y) { return y > std::sqrt(x); }, VIEW,
                                               SIZE, {});
        QCOMPARE(int(image.constScanLine(0)[50]), 0);
        QCOMPARE(int(image.constScanLine(0)[150]), FULL);
        // An odd size, which the cells do not fill evenly.
        QCOMPARE(GraphMath::region([](double, double) { return true; }, VIEW, QSize(13, 7), {}).constScanLine(6)[12],
                 uchar(FULL));
        QVERIFY(GraphMath::region([](double, double) { return true; }, VIEW, QSize(), {}).isNull());
    }
};

QTEST_MAIN(TstRegion)
#include "tst_region.moc"
