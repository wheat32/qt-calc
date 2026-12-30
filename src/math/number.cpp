#include "number.h"

#include <QByteArray>
#include <QRandomGenerator>
#include <QRegularExpression>

#include <utility>

namespace
{
constexpr mpfr_rnd_t ROUNDING = MPFR_RNDN;
constexpr int DECIMAL = 10;

// More digits than PRECISION_BITS holds, so a saved number reads back the same.
constexpr int STORAGE_DIGITS = 160;

constexpr qint64 FULL_CIRCLE_DEGREES  = 360;
constexpr qint64 FULL_CIRCLE_GRADIANS = 400;
constexpr qint64 QUARTERS_PER_CIRCLE  = 4;
constexpr qint64 HALF_CIRCLES         = 2;

// After 0, 1, 2 and 3 quarters of a circle.
constexpr qint64 SINE_AT_QUARTERS[]   = {0, 1, 0, -1};
constexpr qint64 COSINE_AT_QUARTERS[] = {1, 0, -1, 0};

constexpr qint64 MINUTES_PER_DEGREE = 60;
constexpr qint64 SECONDS_PER_DEGREE = 3600;
constexpr qint64 DMS_SHIFT          = 100;

// Above this, x! overflows (3249! is about 6.4e10000); far below it, the gamma
// function is 0 or undefined anyway.
constexpr qint64 FACTORIAL_LIMIT = 3249;

constexpr int RANDOM_DECIMALS = 32;

// Radians beyond this many bits of quarter turns are not compared with the
// multiples of pi: the 512 bits no longer hold the part after the point, so
// every one of them would look like a multiple.
constexpr mpfr_exp_t QUARTER_TURN_BITS = 64;

// How close to a round value a rounding error may be: a result smaller than
// its operands by this many bits is 0.
constexpr mpfr_exp_t EXACT_BITS = Number::PRECISION_BITS - Number::GUARD_BITS;

// 10 to the power of Number::MAX_EXPONENT, the first magnitude not shown.
const Number& largestMagnitude()
{
    static const Number limit = []()
    {
        Number value;
        mpfr_ui_pow_ui(value.raw(), DECIMAL, Number::MAX_EXPONENT, ROUNDING);
        return value;
    }();
    return limit;
}

const Number& smallestMagnitude()
{
    static const Number limit = []()
    {
        Number value;
        mpfr_ui_div(value.raw(), 1, largestMagnitude().raw(), ROUNDING);
        return value;
    }();
    return limit;
}

// What every operation ends with: turns values out of range into their error
// (or 0, when they are too small).
MathResult checked(Number value)
{
    if (mpfr_nan_p(value.raw()) != 0)
    {
        return std::unexpected(MathError::InvalidInput);
    }
    if (mpfr_cmpabs(value.raw(), largestMagnitude().raw()) >= 0)
    {
        return std::unexpected(MathError::Overflow);
    }
    if (mpfr_zero_p(value.raw()) != 0 || mpfr_cmpabs(value.raw(), smallestMagnitude().raw()) < 0)
    {
        return Number(); // also turns -0 into 0
    }
    return value;
}

using UnaryFunction = int (*)(mpfr_ptr, mpfr_srcptr, mpfr_rnd_t);

MathResult apply(const UnaryFunction function, const Number& x)
{
    Number result;
    function(result.raw(), x.raw(), ROUNDING);
    return checked(std::move(result));
}

// When two nearly equal values are subtracted, what is left of their rounding
// errors is not a result: 1/3 * 3 - 1 is 0, not 1e-155.
void dropCancellation(Number& result, const Number& a, const Number& b)
{
    if (mpfr_zero_p(result.raw()) != 0 || mpfr_zero_p(a.raw()) != 0 || mpfr_zero_p(b.raw()) != 0) return;
    const mpfr_exp_t largest = qMax(mpfr_get_exp(a.raw()), mpfr_get_exp(b.raw()));
    if (largest - mpfr_get_exp(result.raw()) >= EXACT_BITS)
    {
        mpfr_set_zero(result.raw(), 1);
    }
}

// A value within rounding of a whole number becomes that number, so that
// the cube root of 27 is an exact 3.
Number snappedToInteger(const Number& value)
{
    Number nearest;
    mpfr_round(nearest.raw(), value.raw());
    if (mpfr_zero_p(nearest.raw()) != 0) return value;
    Number difference;
    mpfr_sub(difference.raw(), value.raw(), nearest.raw(), ROUNDING);
    if (mpfr_zero_p(difference.raw()) != 0) return nearest;
    const mpfr_exp_t distance = mpfr_get_exp(value.raw()) - mpfr_get_exp(difference.raw());
    return distance >= EXACT_BITS ? nearest : value;
}

bool isOddInteger(const Number& value)
{
    if (value.isInteger() == false) return false;
    Number remainder;
    mpfr_fmod(remainder.raw(), value.raw(), Number(2).raw(), ROUNDING);
    return remainder.isZero() == false;
}

// An angle as the trigonometric functions take it: how many quarter turns it
// is when it is a whole number of them, and in radians.
struct Angle
{
    std::optional<qint64> quarterTurns; // 0 to 3
    Number radians;
};

Angle toAngle(const Number& x, const AngleUnit unit)
{
    Angle angle;
    if (unit == AngleUnit::Radians)
    {
        angle.radians = x;
        // Pi itself is rounded, so a multiple of it is never exact: compare
        // with the nearest one.
        Number quarters;
        Number halfPi = Number::pi();
        mpfr_div_ui(halfPi.raw(), halfPi.raw(), HALF_CIRCLES, ROUNDING);
        mpfr_div(quarters.raw(), x.raw(), halfPi.raw(), ROUNDING);
        const Number snapped = snappedToInteger(quarters);
        const bool comparable = quarters.isZero() == true || mpfr_get_exp(quarters.raw()) <= QUARTER_TURN_BITS;
        if (comparable == true && snapped.isInteger() == true)
        {
            Number turn;
            mpfr_fmod(turn.raw(), snapped.raw(), Number(QUARTERS_PER_CIRCLE).raw(), ROUNDING);
            const qint64 quarter = mpfr_get_si(turn.raw(), ROUNDING);
            angle.quarterTurns = (quarter + QUARTERS_PER_CIRCLE) % QUARTERS_PER_CIRCLE;
        }
        return angle;
    }

    const qint64 circle = unit == AngleUnit::Degrees ? FULL_CIRCLE_DEGREES : FULL_CIRCLE_GRADIANS;
    // Whole turns are taken off first, exactly, so large angles stay precise.
    Number reduced;
    mpfr_fmod(reduced.raw(), x.raw(), Number(circle).raw(), ROUNDING);
    Number quarters;
    mpfr_div_si(quarters.raw(), reduced.raw(), circle / QUARTERS_PER_CIRCLE, ROUNDING);
    const Number snapped = snappedToInteger(quarters);
    if (snapped.isInteger() == true)
    {
        const qint64 quarter = mpfr_get_si(snapped.raw(), ROUNDING);
        angle.quarterTurns = (quarter + QUARTERS_PER_CIRCLE) % QUARTERS_PER_CIRCLE;
    }
    mpfr_mul(angle.radians.raw(), reduced.raw(), Number::pi().raw(), ROUNDING);
    mpfr_div_si(angle.radians.raw(), angle.radians.raw(), circle / HALF_CIRCLES, ROUNDING);
    return angle;
}

MathResult fromRadians(const MathResult& radians, const AngleUnit unit)
{
    if (radians.has_value() == false || unit == AngleUnit::Radians)
    {
        return radians;
    }
    const qint64 circle = unit == AngleUnit::Degrees ? FULL_CIRCLE_DEGREES : FULL_CIRCLE_GRADIANS;
    Number result;
    mpfr_mul_si(result.raw(), radians->raw(), circle / HALF_CIRCLES, ROUNDING);
    mpfr_div(result.raw(), result.raw(), Number::pi().raw(), ROUNDING);
    return checked(snappedToInteger(result));
}

// 1 / x where x is a function's value: 1 / 0 there is outside the function's
// domain rather than a division the user asked for.
MathResult reciprocalOf(const MathResult& value)
{
    if (value.has_value() == false)
    {
        return value;
    }
    if (value->isZero() == true)
    {
        return std::unexpected(MathError::InvalidInput);
    }
    return Math::reciprocal(*value);
}

const QRegularExpression& numberPattern()
{
    static const QRegularExpression pattern(
        QStringLiteral(R"(^[+-]?(\d+\.?\d*|\.\d+)([eE][+-]?\d+)?$)"));
    return pattern;
}
} // namespace

// ---------------------------------------------------------------------------
// Number
// ---------------------------------------------------------------------------

Number::Number()
{
    mpfr_init2(m_value, PRECISION_BITS);
    mpfr_set_zero(m_value, 1);
}

Number::Number(const qint64 value)
{
    mpfr_init2(m_value, PRECISION_BITS);
    mpfr_set_si(m_value, static_cast<long>(value), ROUNDING);
}

Number::~Number()
{
    mpfr_clear(m_value);
}

Number::Number(const Number& other)
{
    mpfr_init2(m_value, PRECISION_BITS);
    mpfr_set(m_value, other.m_value, ROUNDING);
}

Number::Number(Number&& other) noexcept
{
    mpfr_init2(m_value, PRECISION_BITS);
    mpfr_swap(m_value, other.m_value);
}

Number& Number::operator=(const Number& other)
{
    if (this != &other)
    {
        mpfr_set(m_value, other.m_value, ROUNDING);
    }
    return *this;
}

Number& Number::operator=(Number&& other) noexcept
{
    mpfr_swap(m_value, other.m_value);
    return *this;
}

// static
std::optional<Number> Number::fromString(const QString& text)
{
    if (numberPattern().match(text).hasMatch() == false) return std::nullopt;
    Number value;
    if (mpfr_set_str(value.m_value, text.toLatin1().constData(), DECIMAL, ROUNDING) != 0) return std::nullopt;
    if (mpfr_number_p(value.m_value) == 0) return std::nullopt;
    if (value.isZero() == true)
    {
        return Number(); // never -0
    }
    return value;
}

// static
Number Number::fromDouble(const double value)
{
    Number number;
    mpfr_set_d(number.m_value, value, ROUNDING);
    return number;
}

// static
Number Number::pi()
{
    Number value;
    mpfr_const_pi(value.m_value, ROUNDING);
    return value;
}

// static
Number Number::euler()
{
    Number value;
    mpfr_exp(value.m_value, Number(1).m_value, ROUNDING);
    return value;
}

double Number::toDouble() const
{
    return mpfr_get_d(m_value, ROUNDING);
}

std::optional<qint64> Number::toInteger() const
{
    if (isInteger() == false || mpfr_fits_slong_p(m_value, ROUNDING) == 0) return std::nullopt;
    return static_cast<qint64>(mpfr_get_si(m_value, ROUNDING));
}

bool Number::isZero() const
{
    return mpfr_zero_p(m_value) != 0;
}

bool Number::isNegative() const
{
    return mpfr_sgn(m_value) < 0;
}

bool Number::isInteger() const
{
    return mpfr_integer_p(m_value) != 0;
}

Number::Digits Number::toDigits(const int count) const
{
    Digits result;
    if (isZero() == true)
    {
        result.digits = QStringLiteral("0");
        return result;
    }
    mpfr_exp_t exponent = 0;
    char* text = mpfr_get_str(nullptr, &exponent, DECIMAL, static_cast<size_t>(count), m_value, ROUNDING);
    result.digits = QString::fromLatin1(text);
    mpfr_free_str(text);
    if (result.digits.startsWith(QLatin1Char('-')) == true)
    {
        result.negative = true;
        result.digits.remove(0, 1);
    }
    while (result.digits.size() > 1 && result.digits.endsWith(QLatin1Char('0')) == true)
    {
        result.digits.chop(1);
    }
    // MPFR puts the decimal point before the first digit, we put it after.
    result.exponent = static_cast<qint64>(exponent) - 1;
    return result;
}

Number Number::rounded(const int decimals) const
{
    Number scale;
    mpfr_ui_pow_ui(scale.m_value, DECIMAL, static_cast<unsigned long>(decimals), ROUNDING);
    Number result;
    mpfr_mul(result.m_value, m_value, scale.m_value, ROUNDING);
    // 1.005 * 100 is a hair below 100.5 when 1.005 was calculated: settle on
    // the digits a person would see before rounding half away from zero.
    const Digits seen = result.toDigits(STORAGE_DIGITS / 2);
    const QString text = QStringLiteral("%1%2e%3")
        .arg(seen.negative == true ? QStringLiteral("-") : QString(), seen.digits)
        .arg(seen.exponent - (seen.digits.size() - 1));
    result = fromString(text).value_or(result);
    mpfr_round(result.m_value, result.m_value);
    mpfr_div(result.m_value, result.m_value, scale.m_value, ROUNDING);
    return result.isZero() == true ? Number() : result;
}

QString Number::toStorageString() const
{
    const Digits value = toDigits(STORAGE_DIGITS);
    QString text = value.negative == true ? QStringLiteral("-") : QString();
    text += value.digits.first(1);
    if (value.digits.size() > 1)
    {
        text += QLatin1Char('.') + value.digits.sliced(1);
    }
    if (value.exponent != 0)
    {
        text += QLatin1Char('e') + QString::number(value.exponent);
    }
    return text;
}

bool operator==(const Number& a, const Number& b)
{
    return mpfr_equal_p(a.m_value, b.m_value) != 0;
}

std::partial_ordering operator<=>(const Number& a, const Number& b)
{
    if (mpfr_unordered_p(a.m_value, b.m_value) != 0)
    {
        return std::partial_ordering::unordered;
    }
    return mpfr_cmp(a.m_value, b.m_value) <=> 0;
}

// ---------------------------------------------------------------------------
// Math
// ---------------------------------------------------------------------------

namespace Math
{
MathResult add(const Number& a, const Number& b)
{
    Number result;
    mpfr_add(result.raw(), a.raw(), b.raw(), ROUNDING);
    dropCancellation(result, a, b);
    return checked(std::move(result));
}

MathResult subtract(const Number& a, const Number& b)
{
    Number result;
    mpfr_sub(result.raw(), a.raw(), b.raw(), ROUNDING);
    dropCancellation(result, a, b);
    return checked(std::move(result));
}

MathResult multiply(const Number& a, const Number& b)
{
    Number result;
    mpfr_mul(result.raw(), a.raw(), b.raw(), ROUNDING);
    return checked(std::move(result));
}

MathResult divide(const Number& a, const Number& b)
{
    if (b.isZero() == true)
    {
        return std::unexpected(a.isZero() == true ? MathError::Undefined : MathError::DivideByZero);
    }
    Number result;
    mpfr_div(result.raw(), a.raw(), b.raw(), ROUNDING);
    return checked(std::move(result));
}

MathResult modulo(const Number& a, const Number& b)
{
    if (b.isZero() == true)
    {
        return std::unexpected(MathError::Undefined);
    }
    Number result;
    mpfr_fmod(result.raw(), a.raw(), b.raw(), ROUNDING);
    // 0.3 mod 0.1 is 0: neither has an exact binary form, so what is left can
    // be a rounding error, or the divisor less one.
    Number quotient;
    mpfr_div(quotient.raw(), a.raw(), b.raw(), ROUNDING);
    if (snappedToInteger(quotient).isInteger() == true)
    {
        return Number();
    }
    return checked(std::move(result));
}

MathResult power(const Number& base, const Number& exponent)
{
    if (base.isZero() == true)
    {
        if (exponent.isNegative() == true)
        {
            return std::unexpected(MathError::DivideByZero);
        }
        return exponent.isZero() == true ? Number(1) : Number();
    }
    const Number exact = snappedToInteger(exponent);
    if (base.isNegative() == true && exact.isInteger() == false)
    {
        // (-8) ^ (1/3): real only when the exponent is one over an odd number.
        Number degree;
        mpfr_ui_div(degree.raw(), 1, exact.raw(), ROUNDING);
        const Number wholeDegree = snappedToInteger(degree);
        if (isOddInteger(wholeDegree) == true)
        {
            return root(base, wholeDegree);
        }
        return std::unexpected(MathError::InvalidInput);
    }
    Number result;
    mpfr_pow(result.raw(), base.raw(), exact.raw(), ROUNDING);
    return checked(snappedToInteger(result));
}

MathResult root(const Number& radicand, const Number& degree)
{
    if (degree.isZero() == true)
    {
        return std::unexpected(MathError::InvalidInput);
    }
    if (radicand.isZero() == true)
    {
        if (degree.isNegative() == true)
        {
            return std::unexpected(MathError::DivideByZero);
        }
        return Number();
    }
    if (radicand.isNegative() == true && isOddInteger(degree) == false)
    {
        return std::unexpected(MathError::InvalidInput);
    }
    Number magnitude;
    mpfr_abs(magnitude.raw(), radicand.raw(), ROUNDING);
    Number exponent;
    mpfr_ui_div(exponent.raw(), 1, degree.raw(), ROUNDING);
    Number result;
    mpfr_pow(result.raw(), magnitude.raw(), exponent.raw(), ROUNDING);
    result = snappedToInteger(result);
    if (radicand.isNegative() == true)
    {
        mpfr_neg(result.raw(), result.raw(), ROUNDING);
    }
    return checked(std::move(result));
}

MathResult logarithm(const Number& value, const Number& base)
{
    const MathResult numerator = naturalLogarithm(value);
    const MathResult denominator = naturalLogarithm(base);
    if (numerator.has_value() == false || denominator.has_value() == false || denominator->isZero() == true)
    {
        return std::unexpected(MathError::InvalidInput);
    }
    const MathResult result = divide(*numerator, *denominator);
    if (result.has_value() == false)
    {
        return result;
    }
    return snappedToInteger(*result);
}

MathResult negate(const Number& x)
{
    return apply(mpfr_neg, x);
}

MathResult absolute(const Number& x)
{
    Number result;
    mpfr_abs(result.raw(), x.raw(), ROUNDING);
    return checked(std::move(result));
}

MathResult reciprocal(const Number& x)
{
    return divide(Number(1), x);
}

MathResult square(const Number& x)
{
    return multiply(x, x);
}

MathResult cube(const Number& x)
{
    const MathResult squared = square(x);
    if (squared.has_value() == false)
    {
        return squared;
    }
    return multiply(*squared, x);
}

MathResult squareRoot(const Number& x)
{
    return apply(mpfr_sqrt, x);
}

MathResult cubeRoot(const Number& x)
{
    return apply(mpfr_cbrt, x);
}

MathResult exponential(const Number& x)
{
    return apply(mpfr_exp, x);
}

MathResult powerOfTen(const Number& x)
{
    return power(Number(DECIMAL), x);
}

MathResult powerOfTwo(const Number& x)
{
    return power(Number(2), x);
}

MathResult naturalLogarithm(const Number& x)
{
    if (x <= Number())
    {
        return std::unexpected(MathError::InvalidInput);
    }
    return apply(mpfr_log, x);
}

MathResult commonLogarithm(const Number& x)
{
    if (x <= Number())
    {
        return std::unexpected(MathError::InvalidInput);
    }
    return apply(mpfr_log10, x);
}

MathResult factorial(const Number& x)
{
    const Number exact = snappedToInteger(x);
    if (exact > Number(FACTORIAL_LIMIT))
    {
        return std::unexpected(MathError::Overflow);
    }
    if (exact.isInteger() == true && exact.isNegative() == true)
    {
        return std::unexpected(MathError::InvalidInput);
    }
    if (exact < Number(-FACTORIAL_LIMIT))
    {
        return Number();
    }
    Number argument;
    mpfr_add_ui(argument.raw(), exact.raw(), 1, ROUNDING);
    Number result;
    mpfr_gamma(result.raw(), argument.raw(), ROUNDING);
    return checked(std::move(result));
}

MathResult floor(const Number& x)
{
    Number result;
    mpfr_floor(result.raw(), snappedToInteger(x).raw());
    return checked(std::move(result));
}

MathResult ceiling(const Number& x)
{
    Number result;
    mpfr_ceil(result.raw(), snappedToInteger(x).raw());
    return checked(std::move(result));
}

MathResult round(const Number& x)
{
    return checked(x.rounded(0));
}

MathResult sine(const Number& x, const AngleUnit unit)
{
    const Angle angle = toAngle(x, unit);
    if (angle.quarterTurns.has_value() == true)
    {
        return Number(SINE_AT_QUARTERS[*angle.quarterTurns]);
    }
    return apply(mpfr_sin, angle.radians);
}

MathResult cosine(const Number& x, const AngleUnit unit)
{
    const Angle angle = toAngle(x, unit);
    if (angle.quarterTurns.has_value() == true)
    {
        return Number(COSINE_AT_QUARTERS[*angle.quarterTurns]);
    }
    return apply(mpfr_cos, angle.radians);
}

MathResult tangent(const Number& x, const AngleUnit unit)
{
    const Angle angle = toAngle(x, unit);
    if (angle.quarterTurns.has_value() == true)
    {
        if (*angle.quarterTurns % HALF_CIRCLES != 0)
        {
            return std::unexpected(MathError::InvalidInput);
        }
        return Number();
    }
    return apply(mpfr_tan, angle.radians);
}

MathResult secant(const Number& x, const AngleUnit unit)
{
    return reciprocalOf(cosine(x, unit));
}

MathResult cosecant(const Number& x, const AngleUnit unit)
{
    return reciprocalOf(sine(x, unit));
}

MathResult cotangent(const Number& x, const AngleUnit unit)
{
    const MathResult sineValue = sine(x, unit);
    const MathResult cosineValue = cosine(x, unit);
    if (sineValue.has_value() == false || cosineValue.has_value() == false || sineValue->isZero() == true)
    {
        return std::unexpected(MathError::InvalidInput);
    }
    return divide(*cosineValue, *sineValue);
}

MathResult arcsine(const Number& x, const AngleUnit unit)
{
    return fromRadians(apply(mpfr_asin, x), unit);
}

MathResult arccosine(const Number& x, const AngleUnit unit)
{
    return fromRadians(apply(mpfr_acos, x), unit);
}

MathResult arctangent(const Number& x, const AngleUnit unit)
{
    return fromRadians(apply(mpfr_atan, x), unit);
}

MathResult arcsecant(const Number& x, const AngleUnit unit)
{
    const MathResult inverse = reciprocalOf(x);
    return inverse.has_value() == true ? arccosine(*inverse, unit) : inverse;
}

MathResult arccosecant(const Number& x, const AngleUnit unit)
{
    const MathResult inverse = reciprocalOf(x);
    return inverse.has_value() == true ? arcsine(*inverse, unit) : inverse;
}

MathResult arccotangent(const Number& x, const AngleUnit unit)
{
    if (x.isZero() == true)
    {
        Number quarter = Number::pi();
        mpfr_div_ui(quarter.raw(), quarter.raw(), HALF_CIRCLES, ROUNDING);
        return fromRadians(quarter, unit);
    }
    const MathResult inverse = reciprocalOf(x);
    return inverse.has_value() == true ? arctangent(*inverse, unit) : inverse;
}

MathResult hyperbolicSine(const Number& x)
{
    return apply(mpfr_sinh, x);
}

MathResult hyperbolicCosine(const Number& x)
{
    return apply(mpfr_cosh, x);
}

MathResult hyperbolicTangent(const Number& x)
{
    return apply(mpfr_tanh, x);
}

MathResult hyperbolicSecant(const Number& x)
{
    return apply(mpfr_sech, x);
}

MathResult hyperbolicCosecant(const Number& x)
{
    return reciprocalOf(hyperbolicSine(x));
}

MathResult hyperbolicCotangent(const Number& x)
{
    return reciprocalOf(hyperbolicTangent(x));
}

MathResult inverseHyperbolicSine(const Number& x)
{
    return apply(mpfr_asinh, x);
}

MathResult inverseHyperbolicCosine(const Number& x)
{
    return apply(mpfr_acosh, x);
}

MathResult inverseHyperbolicTangent(const Number& x)
{
    if (*absolute(x) >= Number(1))
    {
        return std::unexpected(MathError::InvalidInput);
    }
    return apply(mpfr_atanh, x);
}

MathResult inverseHyperbolicSecant(const Number& x)
{
    const MathResult inverse = reciprocalOf(x);
    return inverse.has_value() == true ? inverseHyperbolicCosine(*inverse) : inverse;
}

MathResult inverseHyperbolicCosecant(const Number& x)
{
    const MathResult inverse = reciprocalOf(x);
    return inverse.has_value() == true ? inverseHyperbolicSine(*inverse) : inverse;
}

MathResult inverseHyperbolicCotangent(const Number& x)
{
    const MathResult inverse = reciprocalOf(x);
    return inverse.has_value() == true ? inverseHyperbolicTangent(*inverse) : inverse;
}

MathResult toDegreesMinutesSeconds(const Number& x)
{
    // In whole and fractional seconds, D * 3600 + M * 60 + S, then written
    // with two decimal places each for the minutes and the seconds.
    const Number total = snappedToInteger(*multiply(x, Number(SECONDS_PER_DEGREE)));
    Number degrees;
    Number rest;
    mpfr_div_si(degrees.raw(), total.raw(), SECONDS_PER_DEGREE, ROUNDING);
    mpfr_trunc(degrees.raw(), degrees.raw());
    mpfr_fmod(rest.raw(), total.raw(), Number(SECONDS_PER_DEGREE).raw(), ROUNDING);
    Number minutes;
    Number seconds;
    mpfr_div_si(minutes.raw(), rest.raw(), MINUTES_PER_DEGREE, ROUNDING);
    mpfr_trunc(minutes.raw(), minutes.raw());
    mpfr_fmod(seconds.raw(), rest.raw(), Number(MINUTES_PER_DEGREE).raw(), ROUNDING);

    Number result = degrees;
    mpfr_div_si(minutes.raw(), minutes.raw(), DMS_SHIFT, ROUNDING);
    mpfr_div_si(seconds.raw(), seconds.raw(), DMS_SHIFT * DMS_SHIFT, ROUNDING);
    mpfr_add(result.raw(), result.raw(), minutes.raw(), ROUNDING);
    mpfr_add(result.raw(), result.raw(), seconds.raw(), ROUNDING);
    return checked(std::move(result));
}

MathResult fromDegreesMinutesSeconds(const Number& x)
{
    // The digits after the point are MMSS and then fractions of a second.
    const Number shifted = snappedToInteger(*multiply(x, Number(DMS_SHIFT * DMS_SHIFT)));
    Number degrees;
    Number rest;
    mpfr_div_si(degrees.raw(), shifted.raw(), DMS_SHIFT * DMS_SHIFT, ROUNDING);
    mpfr_trunc(degrees.raw(), degrees.raw());
    mpfr_fmod(rest.raw(), shifted.raw(), Number(DMS_SHIFT * DMS_SHIFT).raw(), ROUNDING);
    Number minutes;
    Number seconds;
    mpfr_div_si(minutes.raw(), rest.raw(), DMS_SHIFT, ROUNDING);
    mpfr_trunc(minutes.raw(), minutes.raw());
    mpfr_fmod(seconds.raw(), rest.raw(), Number(DMS_SHIFT).raw(), ROUNDING);

    Number result = degrees;
    mpfr_div_si(minutes.raw(), minutes.raw(), MINUTES_PER_DEGREE, ROUNDING);
    mpfr_div_si(seconds.raw(), seconds.raw(), SECONDS_PER_DEGREE, ROUNDING);
    mpfr_add(result.raw(), result.raw(), minutes.raw(), ROUNDING);
    mpfr_add(result.raw(), result.raw(), seconds.raw(), ROUNDING);
    return checked(snappedToInteger(result));
}

Number random()
{
    QString text = QStringLiteral("0.");
    for (int i = 0; i < RANDOM_DECIMALS; ++i)
    {
        text += QString::number(QRandomGenerator::global()->bounded(DECIMAL));
    }
    return Number::fromString(text).value_or(Number());
}
} // namespace Math
