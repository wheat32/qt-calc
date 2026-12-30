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

    void parse_inequalities()
    {
        // As they are typed, whether y is on one side alone, whether the curve
        // belongs to it, and whether it is true at (1, 2) and at (1, 0).
        struct Case
        {
            const char* text;
            bool isFunction;
            bool includesCurve;
            bool above;
            bool below;
        };
        for (const Case& one : {Case{"y > x", true, false, true, false}, Case{"y >= x", true, true, true, false},
                                Case{"y<x", true, false, false, true}, Case{"y \u2264 x", true, true, false, true},
                                Case{"x < y", true, false, true, false}, Case{"x \u2265 y", true, true, false, true},
                                Case{"x^2 + y^2 < 4", false, false, false, true},
                                Case{"x + y >= 3", false, true, true, false}})
        {
            const auto equation = Equation::parse(QString::fromUtf8(one.text));
            QVERIFY2(equation.has_value(), one.text);
            QVERIFY2(equation->isInequality(), one.text);
            QVERIFY2(equation->isFunction() == one.isFunction, one.text);
            QVERIFY2(equation->includesCurve() == one.includesCurve, one.text);
            QVERIFY2(equation->isTrue(1.0, 2.0, AngleUnit::Radians) == one.above, one.text);
            QVERIFY2(equation->isTrue(1.0, 0.0, AngleUnit::Radians) == one.below, one.text);
        }
        QVERIFY(Equation::parse(QStringLiteral("y = x"))->isInequality() == false);
        // Where the other side has no value there is nothing to compare with.
        QVERIFY(Equation::parse(QStringLiteral("y > sqrt(x)"))->isTrue(-1.0, 5.0, AngleUnit::Radians) == false);
    }

    void parse_theSameFunctionTheOtherWayAround()
    {
        const auto equation = Equation::parse(QStringLiteral("x^2 = y"));
        QVERIFY(equation.has_value());
        QVERIFY(equation->isFunction());
        QCOMPARE(equation->at(3.0, AngleUnit::Radians), 9.0);
    }

    void parse_parameters()
    {
        auto equation = Equation::parse(QStringLiteral("y = ax^2 + b"));
        QVERIFY(equation.has_value());
        QCOMPARE(equation->parameters(), QStringList({QStringLiteral("a"), QStringLiteral("b")}));
        QCOMPARE(equation->at(3.0, AngleUnit::Radians), 10.0);
        equation->setParameter(QStringLiteral("a"), 2.0);
        equation->setParameter(QStringLiteral("b"), -0.5);
        QCOMPARE(equation->at(3.0, AngleUnit::Radians), 17.5);

        auto circle = Equation::parse(QStringLiteral("x^2 + y^2 = r^2 + rx"));
        QCOMPARE(circle->parameters(), QStringList({QStringLiteral("r")}));
        circle->setParameter(QStringLiteral("r"), 2.0);
        QCOMPARE(circle->value(1.0, 2.0, AngleUnit::Radians), -1.0);
        QVERIFY(Equation::parse(QStringLiteral("y = sin(x) + e"))->parameters().isEmpty());
        // The name of the function itself is none.
        QVERIFY(Equation::parse(QStringLiteral("g(x) = x"))->parameters().isEmpty());
    }

    void parse_errors()
    {
        QVERIFY(Equation::parse(QStringLiteral("x < y < 2")).has_value() == false);
        QVERIFY(Equation::parse(QStringLiteral("y = < 2")).has_value() == false);
        QVERIFY(Equation::parse(QStringLiteral("1 = 1")).has_value() == false);
        QVERIFY(Equation::parse(QStringLiteral("a = 3")).has_value() == false);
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

    void numberFrom_readsWhatTextOfWrites()
    {
        for (const char* name : {"C", "en_US", "de_DE", "fr_FR", "sv_SE", "nb_NO", "fa_IR", "ar_EG", "he_IL", "hi_IN",
                                 "de_CH", "uk_UA", "my_MM", "sl_SI"})
        {
            const QLocale locale{QString::fromLatin1(name)};
            for (const double value : {0.0, -10.0, 0.1, -1234.5, 1234567.0, 2.5e12, -3e-7})
            {
                const QString text = GraphMath::textOf(value, locale);
                const std::optional<double> read = GraphMath::numberFrom(text, locale);
                QVERIFY2(read.has_value(), qPrintable(QString::fromLatin1(name) + QLatin1Char(' ') + text));
                QCOMPARE(*read, value);
            }
        }
    }

    void numberFrom_calculations()
    {
        QCOMPARE(GraphMath::numberFrom(QStringLiteral("2pi"), QLocale::c()), 2.0 * M_PI);
        QCOMPARE(GraphMath::numberFrom(QStringLiteral("-1/4"), QLocale::c()), -0.25);
        for (const char* text : {"", "-", "x", "1/0", "2 3 +"})
        {
            QVERIFY2(GraphMath::numberFrom(QString::fromLatin1(text), QLocale::c()).has_value() == false, text);
        }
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
