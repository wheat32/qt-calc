#include <QtTest/QtTest>

#include "math/number.h"

namespace
{
constexpr int SHOWN_DIGITS = 32;

Number number(const char* text)
{
    return *Number::fromString(QString::fromLatin1(text));
}

// The digits and exponent of a value rounded to what the app shows at most.
QString shown(const MathResult& result)
{
    if (result.has_value() == false)
    {
        return QStringLiteral("error");
    }
    const Number::Digits digits = result->toDigits(SHOWN_DIGITS);
    return QStringLiteral("%1%2e%3").arg(digits.negative == true ? QStringLiteral("-") : QString(), digits.digits)
        .arg(digits.exponent);
}
} // namespace

class TstNumber : public QObject
{
    Q_OBJECT

private slots:
    void fromString_validAndInvalidText()
    {
        QVERIFY(Number::fromString(QStringLiteral("1.5e-7")).has_value());
        QVERIFY(Number::fromString(QStringLiteral("-.5")).has_value());
        QVERIFY(Number::fromString(QStringLiteral("3.")).has_value());
        QVERIFY(Number::fromString(QString()).has_value() == false);
        QVERIFY(Number::fromString(QStringLiteral("1,5")).has_value() == false);
        QVERIFY(Number::fromString(QStringLiteral("nan")).has_value() == false);
        QVERIFY(Number::fromString(QStringLiteral("0x10")).has_value() == false);
        QVERIFY(Number::fromString(QStringLiteral("-0"))->isNegative() == false);
    }

    void storageString_roundTrips()
    {
        const Number third = *Math::divide(Number(1), Number(3));
        QVERIFY(*Number::fromString(third.toStorageString()) == third);
        QCOMPARE(number("-1250").toStorageString(), QStringLiteral("-1.25e3"));
        QCOMPARE(Number().toStorageString(), QStringLiteral("0"));
    }

    void add_decimalFractions_areExactWhenShown()
    {
        QCOMPARE(shown(Math::add(number("0.1"), number("0.2"))), QStringLiteral("3e-1"));
    }

    void subtract_nearlyEqualValues_isZero()
    {
        const Number third = *Math::divide(Number(1), Number(3));
        const Number one = *Math::multiply(third, Number(3));
        QVERIFY(Math::subtract(one, Number(1))->isZero());
        const Number root = *Math::squareRoot(Number(2));
        QVERIFY(Math::subtract(*Math::square(root), Number(2))->isZero());
    }

    void subtract_smallRealDifference_isKept()
    {
        QCOMPARE(shown(Math::subtract(number("1.00000000000000000000000000000000000001"), Number(1))),
                 QStringLiteral("1e-38"));
    }

    void divide_byZero()
    {
        QCOMPARE(Math::divide(Number(1), Number()).error(), MathError::DivideByZero);
        QCOMPARE(Math::divide(Number(), Number()).error(), MathError::Undefined);
    }

    void modulo_signAndFractions()
    {
        QVERIFY(*Math::modulo(Number(-7), Number(3)) == Number(-1));
        QVERIFY(*Math::modulo(Number(7), Number(-3)) == Number(1));
        QVERIFY(Math::modulo(number("0.3"), number("0.1"))->isZero());
        QCOMPARE(shown(Math::modulo(number("5.5"), Number(2))), QStringLiteral("15e0"));
        QCOMPARE(Math::modulo(Number(5), Number()).error(), MathError::Undefined);
    }

    void power_specialCases()
    {
        QVERIFY(*Math::power(Number(2), Number(10)) == Number(1024));
        QVERIFY(*Math::power(Number(), Number()) == Number(1));
        QCOMPARE(Math::power(Number(), Number(-1)).error(), MathError::DivideByZero);
        QCOMPARE(Math::power(Number(-2), number("0.5")).error(), MathError::InvalidInput);
        const Number third = *Math::divide(Number(1), Number(3));
        QVERIFY(*Math::power(Number(-8), third) == Number(-2));
        QCOMPARE(Math::power(Number(10), Number(10000)).error(), MathError::Overflow);
        QVERIFY(Math::power(Number(10), Number(-10001))->isZero());
    }

    void root_oddAndEven()
    {
        QVERIFY(*Math::root(Number(27), Number(3)) == Number(3));
        QVERIFY(*Math::root(Number(-27), Number(3)) == Number(-3));
        QCOMPARE(Math::root(Number(-16), Number(4)).error(), MathError::InvalidInput);
        QCOMPARE(Math::root(Number(16), Number()).error(), MathError::InvalidInput);
    }

    void logarithm_exactPowers()
    {
        QVERIFY(*Math::logarithm(Number(8), Number(2)) == Number(3));
        QVERIFY(*Math::commonLogarithm(Number(1000)) == Number(3));
        QCOMPARE(Math::naturalLogarithm(Number()).error(), MathError::InvalidInput);
        QCOMPARE(Math::logarithm(Number(8), Number(1)).error(), MathError::InvalidInput);
    }

    void factorial_wholeFractionalAndInvalid()
    {
        QVERIFY(*Math::factorial(Number()) == Number(1));
        QVERIFY(*Math::factorial(Number(20)) == Number(2432902008176640000));
        // (1/2)! is half the square root of pi.
        const Number expected = *Math::divide(*Math::squareRoot(Number::pi()), Number(2));
        QCOMPARE(shown(Math::factorial(number("0.5"))), shown(expected));
        QCOMPARE(Math::factorial(Number(-1)).error(), MathError::InvalidInput);
        QCOMPARE(Math::factorial(Number(4000)).error(), MathError::Overflow);
    }

    void trigonometry_exactAngles()
    {
        QVERIFY(Math::sine(Number(180), AngleUnit::Degrees)->isZero());
        QVERIFY(*Math::sine(Number(-90), AngleUnit::Degrees) == Number(-1));
        QVERIFY(Math::cosine(Number(100), AngleUnit::Gradians)->isZero());
        QVERIFY(Math::sine(Number::pi(), AngleUnit::Radians)->isZero());
        QCOMPARE(shown(Math::sine(Number(30), AngleUnit::Degrees)), QStringLiteral("5e-1"));
        QCOMPARE(shown(Math::tangent(Number(45), AngleUnit::Degrees)), QStringLiteral("1e0"));
        QCOMPARE(Math::tangent(Number(90), AngleUnit::Degrees).error(), MathError::InvalidInput);
        QCOMPARE(Math::cosecant(Number(), AngleUnit::Degrees).error(), MathError::InvalidInput);
    }

    void trigonometry_hugeRadians_isNotTakenForAMultipleOfPi()
    {
        const MathResult result = Math::sine(number("1e300"), AngleUnit::Radians);
        QVERIFY(result.has_value());
        QVERIFY(result->isInteger() == false);
    }

    void inverseTrigonometry_roundTrips()
    {
        QVERIFY(*Math::arcsine(Number(1), AngleUnit::Degrees) == Number(90));
        QVERIFY(*Math::arctangent(Number(1), AngleUnit::Gradians) == Number(50));
        QVERIFY(*Math::arccotangent(Number(), AngleUnit::Degrees) == Number(90));
        QCOMPARE(Math::arcsine(Number(2), AngleUnit::Degrees).error(), MathError::InvalidInput);
        QCOMPARE(Math::inverseHyperbolicTangent(Number(1)).error(), MathError::InvalidInput);
        QCOMPARE(shown(Math::inverseHyperbolicSine(*Math::hyperbolicSine(Number(2)))), QStringLiteral("2e0"));
    }

    void degreesMinutesSeconds_bothWays()
    {
        QCOMPARE(shown(Math::toDegreesMinutesSeconds(number("1.5"))), QStringLiteral("13e0"));
        QCOMPARE(shown(Math::toDegreesMinutesSeconds(number("-12.5125"))), QStringLiteral("-123045e1"));
        QCOMPARE(shown(Math::fromDegreesMinutesSeconds(number("12.3045"))), QStringLiteral("125125e1"));
    }

    void rounded_halvesAwayFromZero()
    {
        QCOMPARE(shown(number("1.005").rounded(2)), QStringLiteral("101e0"));
        QCOMPARE(shown(number("-2.5").rounded(0)), QStringLiteral("-3e0"));
        QVERIFY(number("-0.001").rounded(2).isNegative() == false);
    }

    void random_isInRange()
    {
        const Number value = Math::random();
        QVERIFY(value >= Number());
        QVERIFY(value < Number(1));
    }
};

QTEST_MAIN(TstNumber)
#include "tst_number.moc"
