#include <QtTest/QtTest>

#include <cmath>

#include "math/graphMath.h"

using GraphMath::Equation;

namespace
{
constexpr double TOLERANCE = 1e-9;
const QRectF VIEW(-10.0, -10.0, 20.0, 20.0);
} // namespace

class TstGraphMath : public QObject
{
    Q_OBJECT

private slots:
    void parse_functions()
    {
        for (const char* text : {"x^2", "y = x^2", "f(x)=x^2", " y=x*x"})
        {
            const auto equation = Equation::parse(QString::fromLatin1(text));
            QVERIFY2(equation.has_value(), text);
            QVERIFY(equation->isFunction());
            QCOMPARE(equation->at(3.0, AngleUnit::Radians), 9.0);
            QCOMPARE(equation->value(3.0, 10.0, AngleUnit::Radians), 1.0);
        }
    }

    void parse_relations()
    {
        const auto circle = Equation::parse(QStringLiteral("x^2 + y^2 = 9"));
        QVERIFY(circle.has_value());
        QVERIFY(circle->isFunction() == false);
        QCOMPARE(circle->value(3.0, 0.0, AngleUnit::Radians), 0.0);
        // Vertical lines and y on both sides are not functions of x either.
        QVERIFY(Equation::parse(QStringLiteral("x = 3"))->isFunction() == false);
        QVERIFY(Equation::parse(QStringLiteral("y = x + y^2"))->isFunction() == false);
    }

    void parse_errors()
    {
        QVERIFY(Equation::parse(QStringLiteral("x + y")).has_value() == false);
        QVERIFY(Equation::parse(QStringLiteral("y = ")).has_value() == false);
        QVERIFY(Equation::parse(QStringLiteral("x = y = 2")).has_value() == false);
        QVERIFY(Equation::parse(QStringLiteral("y = foo(x)")).has_value() == false);
    }

    void curve_ofAContinuousFunction_isOneLine()
    {
        const QList<GraphMath::Polyline> lines =
            GraphMath::curve([](const double x) { return x * x * x; }, VIEW, 200);
        QCOMPARE(lines.size(), 1);
        QCOMPARE(lines.constFirst().size(), 201);
    }

    void curve_ofTangent_isSplitAtItsPoles()
    {
        // Poles at odd multiples of pi/2: 6 of them between -10 and 10.
        const QList<GraphMath::Polyline> lines =
            GraphMath::curve([](const double x) { return std::tan(x); }, VIEW, 777);
        QCOMPARE(lines.size(), 7);
    }

    void curve_outsideTheDomain_isLeftOut()
    {
        const QList<GraphMath::Polyline> lines =
            GraphMath::curve([](const double x) { return std::sqrt(x); }, VIEW, 200);
        QCOMPARE(lines.size(), 1);
        QVERIFY(lines.constFirst().constFirst().x() >= 0.0);
    }

    void curve_ofASteepFunction_isNotSplit()
    {
        const QList<GraphMath::Polyline> lines =
            GraphMath::curve([](const double x) { return 1000.0 * x; }, VIEW, 100);
        QCOMPARE(lines.size(), 1);
    }

    void contour_ofACircle_staysOnIt()
    {
        const QList<QLineF> segments = GraphMath::contour(
            [](const double x, const double y) { return x * x + y * y - 9.0; }, VIEW, 100, 100);
        QVERIFY(segments.size() > 50);
        double length = 0.0;
        for (const QLineF& segment : segments)
        {
            QVERIFY(std::abs(std::hypot(segment.x1(), segment.y1()) - 3.0) < 0.02);
            length += segment.length();
        }
        QVERIFY(std::abs(length - 6.0 * M_PI) < 0.1);
    }

    void gridStep_isARoundNumber()
    {
        QVERIFY(std::abs(GraphMath::gridStep(20.0, 400.0, 40.0) - 2.0) < TOLERANCE);
        QVERIFY(std::abs(GraphMath::gridStep(20.0, 400.0, 50.0) - 5.0) < TOLERANCE);
        QVERIFY(std::abs(GraphMath::gridStep(0.02, 400.0, 40.0) - 0.002) < TOLERANCE);
        QVERIFY(std::abs(GraphMath::gridStep(20.0, 400.0, 120.0) - 10.0) < TOLERANCE);
        QCOMPARE(GraphMath::gridStep(0.0, 400.0, 40.0), 1.0);
    }
};

QTEST_MAIN(TstGraphMath)
#include "tst_graphMath.moc"
