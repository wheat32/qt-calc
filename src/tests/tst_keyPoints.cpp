#include <QtTest/QtTest>

#include <cmath>

#include "math/keyPoints.h"

using GraphMath::CurveShape;
using GraphMath::Equation;
using GraphMath::KeyPoint;
using Kind = GraphMath::KeyPoint::Kind;

namespace
{
constexpr QSize SIZE(400, 400);
const QRectF VIEW(-7.7, -7.7, 15.4, 15.4);
constexpr double TOLERANCE = 1e-6;

CurveShape shapeOf(const QString& text, const QRectF& view)
{
    const auto parsed = Equation::parse(text);
    if (parsed.has_value() == false)
    {
        return {};
    }
    const Equation equation = *parsed;
    CurveShape shape;
    shape.relation = [equation](const double x, const double y) { return equation.value(x, y, AngleUnit::Radians); };
    if (equation.isFunction() == true)
    {
        shape.function = [equation](const double x) { return equation.at(x, AngleUnit::Radians); };
    }
    else
    {
        shape.lines = GraphMath::contour(shape.relation, view, 100, 100);
    }
    return shape;
}

QList<KeyPoint> pointsOf(const QStringList& equations, const QRectF& view = VIEW)
{
    QList<CurveShape> shapes;
    for (const QString& equation : equations)
    {
        shapes.append(shapeOf(equation, view));
    }
    return GraphMath::keyPoints(shapes, view, SIZE);
}

// "Max(1.5708, 1) Zero(...)", sorted, to compare and to read in a failure.
QString describe(const QList<KeyPoint>& points)
{
    QStringList texts;
    for (const KeyPoint& point : points)
    {
        static const QStringList names = {QStringLiteral("Cross"), QStringLiteral("Max"), QStringLiteral("Min"),
                                          QStringLiteral("Zero"), QStringLiteral("Y")};
        const auto text = [](const double value)
        {
            return QString::number(std::abs(value) < TOLERANCE ? 0.0 : value, 'g', 5);
        };
        texts.append(QStringLiteral("%1(%2, %3)").arg(names.at(static_cast<int>(point.kind)), text(point.point.x()),
                                                     text(point.point.y())));
    }
    texts.sort();
    return texts.join(QLatin1Char(' '));
}
} // namespace

class TstKeyPoints : public QObject
{
    Q_OBJECT

private slots:
    void keyPoints_data()
    {
        QTest::addColumn<QStringList>("equations");
        QTest::addColumn<QString>("expected");
        const auto row = [](const QStringList& equations, const char* expected)
        {
            QTest::newRow(qPrintable(equations.join(QStringLiteral(" | ")))) << equations
                                                                              << QString::fromLatin1(expected);
        };
        // Functions
        row({QStringLiteral("x^2 - 4")}, "Min(0, -4) Zero(-2, 0) Zero(2, 0)");
        row({QStringLiteral("(x-2)^2")}, "Min(2, 0) Y(0, 4)");
        row({QStringLiteral("(x-2)^3")}, "Zero(2, 0)"); // y at 0 is -8, out of sight
        row({QStringLiteral("-abs(x - 1) + 3")}, "Max(1, 3) Y(0, 2) Zero(-2, 0) Zero(4, 0)");
        row({QStringLiteral("sin(x)")}, "Max(-4.7124, 1) Max(1.5708, 1) Min(-1.5708, -1) Min(4.7124, -1) "
                                        "Zero(-3.1416, 0) Zero(-6.2832, 0) Zero(0, 0) Zero(3.1416, 0) Zero(6.2832, 0)");
        row({QStringLiteral("sqrt(9 - x^2)")}, "Max(0, 3) Zero(-3, 0) Zero(3, 0)");
        row({QStringLiteral("cbrt(x)")}, "Zero(0, 0)");
        row({QStringLiteral("x^2 + 0.0001")}, "Min(0, 0.0001)");
        // Neither poles nor jumps are points of a curve.
        row({QStringLiteral("1/x")}, "");
        row({QStringLiteral("1/x^2")}, "");
        row({QStringLiteral("1/(x-0.013)")}, "");
        row({QStringLiteral("floor(x) + 0.5")}, "Y(0, 0.5)");
        row({QStringLiteral("x - floor(x) + 1")}, "Y(0, 1)");
        row({QStringLiteral("abs(x)/x")}, "");
        // Straight and flat ones
        row({QStringLiteral("2")}, "Y(0, 2)");
        row({QStringLiteral("0")}, "Y(0, 0)");
        row({QStringLiteral("2x + 1")}, "Y(0, 1) Zero(-0.5, 0)");
        row({QStringLiteral("min(x, 2)")}, "Zero(0, 0)");
        // Between two functions
        row({QStringLiteral("x^2"), QStringLiteral("x + 2")}, "Cross(-1, 1) Cross(2, 4) Min(0, 0) Y(0, 2) Zero(-2, 0)");
        row({QStringLiteral("x^2"), QStringLiteral("2x - 1")}, "Cross(1, 1) Min(0, 0) Y(0, -1) Zero(0.5, 0)");
        row({QStringLiteral("x"), QStringLiteral("x")}, "Zero(0, 0)");
        // Other curves
        row({QStringLiteral("x^2 + y^2 = 9")}, "Max(0, 3) Min(0, -3) Zero(-3, 0) Zero(3, 0)");
        row({QStringLiteral("(x-1)^2 + (y+2)^2 = 4")}, "Max(1, 0) Min(1, -4) Y(0, -0.26795) Y(0, -3.7321)");
        row({QStringLiteral("x = 3")}, "Zero(3, 0)");
        row({QStringLiteral("y + y = 4")}, "Y(0, 2)");
        row({QStringLiteral("x = y^2 - 1")}, "Y(0, -1) Y(0, 1) Zero(-1, 0)");
        row({QStringLiteral("x = 3"), QStringLiteral("x + 1")}, "Cross(3, 4) Y(0, 1) Zero(-1, 0) Zero(3, 0)");
        row({QStringLiteral("x^2 + y^2 = 25"), QStringLiteral("x + 1")},
            "Cross(-4, -3) Cross(3, 4) Max(0, 5) Min(0, -5) Y(0, 1) Zero(-1, 0) Zero(-5, 0) Zero(5, 0)");
        row({QStringLiteral("x^2 + y^2 = 25"), QStringLiteral("(x-6)^2 + y^2 = 25")},
            "Cross(3, -4) Cross(3, 4) Max(0, 5) Max(6, 5) Min(0, -5) Min(6, -5) Zero(-5, 0) Zero(1, 0) Zero(5, 0)");
        row({QStringLiteral("x = 2"), QStringLiteral("y + y = 3")}, "Cross(2, 1.5) Y(0, 1.5) Zero(2, 0)");
        // Inequalities have the points of their curves.
        row({QStringLiteral("y < 2x + 1"), QStringLiteral("x + y > 4")},
            "Cross(1, 3) Y(0, 1) Y(0, 4) Zero(-0.5, 0) Zero(4, 0)");
    }

    void keyPoints()
    {
        QFETCH(const QStringList, equations);
        QFETCH(const QString, expected);
        QCOMPARE(describe(pointsOf(equations)), expected);
    }

    void keyPoints_areExact()
    {
        for (const KeyPoint& point : pointsOf({QStringLiteral("cos(x)")}))
        {
            if (point.kind == Kind::Zero)
            {
                QVERIFY(std::abs(std::cos(point.point.x())) < 1e-12);
            }
            else
            {
                QVERIFY(std::abs(std::abs(point.point.y()) - 1.0) < 1e-12);
                QVERIFY(std::abs(std::sin(point.point.x())) < 1e-7);
            }
        }
    }

    void keyPoints_ofAPattern_areLeftOut()
    {
        QCOMPARE(describe(pointsOf({QStringLiteral("sin(50x)")})), QStringLiteral("Y(0, 0)"));
        QVERIFY(pointsOf({QStringLiteral("sin(xy) = 0.5")}, QRectF(-50.0, -50.0, 100.0, 100.0)).size() < 40);
    }

    void keyPoints_atDifferentScales()
    {
        QCOMPARE(describe(pointsOf({QStringLiteral("1000x - 500")}, QRectF(-1.03, -1000.0, 2.0, 2000.0))),
                 QStringLiteral("Y(0, -500) Zero(0.5, 0)"));
        QCOMPARE(describe(pointsOf({QStringLiteral("x^2 + y^2/10000 = 1")}, QRectF(-2.0, -150.0, 4.1, 310.0))),
                 QStringLiteral("Max(0, 100) Min(0, -100) Zero(-1, 0) Zero(1, 0)"));
        QCOMPARE(describe(pointsOf({QStringLiteral("(x - 1000)^2 + 1")}, QRectF(999.0, 0.0, 2.1, 2.1))),
                 QStringLiteral("Min(1000, 1)"));
    }

    void keyPoints_ofNothing()
    {
        QVERIFY(GraphMath::keyPoints({}, VIEW, SIZE).isEmpty());
        QVERIFY(GraphMath::keyPoints({shapeOf(QStringLiteral("x"), VIEW)}, VIEW, QSize()).isEmpty());
    }
};

QTEST_MAIN(TstKeyPoints)
#include "tst_keyPoints.moc"
