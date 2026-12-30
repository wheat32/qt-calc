#pragma once

// number.h
// The numbers the calculator works with: 512-bit floating point (about 154
// decimal digits) on top of MPFR, far beyond the 32 digits that are ever
// shown, so rounding in the last places never reaches the display.
//
// Everything that can fail returns a MathResult: either the Number, or the
// MathError that says why there is none.

#include <QString>
#include <QtTypes>

#include <compare>
#include <expected>
#include <optional>

#include <mpfr.h>

enum class MathError
{
    DivideByZero, // 1 / 0
    Undefined,    // 0 / 0
    InvalidInput, // the square root of -1
    Overflow,     // larger than Number::MAX_EXPONENT allows
};

enum class AngleUnit { Degrees, Radians, Gradians };

class Number
{
public:
    // Precision in bits, and the part of it a result may lose to rounding
    // before it counts as wrong rather than as exact.
    static constexpr int PRECISION_BITS = 512;
    static constexpr int GUARD_BITS     = 32;
    // Results of 1e10000 and more are an overflow; those below 1e-10000 are 0.
    static constexpr int MAX_EXPONENT = 10000;

    Number();
    // NOLINTNEXTLINE(google-explicit-constructor): integers are numbers.
    Number(qint64 value);
    ~Number();
    Number(const Number& other);
    Number(Number&& other) noexcept;
    Number& operator=(const Number& other);
    Number& operator=(Number&& other) noexcept;

    // Reads "12", "-0.5" or "1.5e-7": digits with "." as the decimal point,
    // whatever the locale. Nothing when the text is not such a number.
    static std::optional<Number> fromString(const QString& text);
    static Number fromDouble(double value);

    static Number pi();
    static Number euler();

    [[nodiscard]] double toDouble() const;
    // The value as an integer when it is one and fits, otherwise nothing.
    [[nodiscard]] std::optional<qint64> toInteger() const;

    [[nodiscard]] bool isZero() const;
    [[nodiscard]] bool isNegative() const;
    [[nodiscard]] bool isInteger() const;

    // The value rounded to `count` significant digits: the digits without a
    // sign, and the exponent of the first one (12.5 is "125" and 1). Zero is
    // "0" and 0. Trailing zeros are dropped.
    struct Digits
    {
        QString digits;
        qint64 exponent = 0;
        bool negative = false;
    };
    [[nodiscard]] Digits toDigits(int count) const;
    // The value rounded to `decimals` places after the decimal point.
    [[nodiscard]] Number rounded(int decimals) const;
    // Every digit needed to read the same value back, for saving it.
    [[nodiscard]] QString toStorageString() const;

    [[nodiscard]] mpfr_srcptr raw() const { return m_value; }
    [[nodiscard]] mpfr_ptr raw() { return m_value; }

    friend bool operator==(const Number& a, const Number& b);
    friend std::partial_ordering operator<=>(const Number& a, const Number& b);

private:
    mpfr_t m_value;
};

using MathResult = std::expected<Number, MathError>;

// ---------------------------------------------------------------------------
// The operations and functions of the calculator.
// ---------------------------------------------------------------------------
namespace Math
{
MathResult add(const Number& a, const Number& b);
MathResult subtract(const Number& a, const Number& b);
MathResult multiply(const Number& a, const Number& b);
MathResult divide(const Number& a, const Number& b);
// The remainder with the sign of the dividend: -7 mod 3 is -1.
MathResult modulo(const Number& a, const Number& b);
MathResult power(const Number& base, const Number& exponent);
// The `degree`-th root; an odd one also exists for a negative radicand.
MathResult root(const Number& radicand, const Number& degree);
MathResult logarithm(const Number& value, const Number& base);

MathResult negate(const Number& x);
MathResult absolute(const Number& x);
MathResult reciprocal(const Number& x);
MathResult square(const Number& x);
MathResult cube(const Number& x);
MathResult squareRoot(const Number& x);
MathResult cubeRoot(const Number& x);
MathResult exponential(const Number& x);
MathResult powerOfTen(const Number& x);
MathResult powerOfTwo(const Number& x);
MathResult naturalLogarithm(const Number& x);
MathResult commonLogarithm(const Number& x);
// n! for whole numbers, and the gamma function's x! between them.
MathResult factorial(const Number& x);
MathResult floor(const Number& x);
MathResult ceiling(const Number& x);
MathResult round(const Number& x);

MathResult sine(const Number& x, AngleUnit unit);
MathResult cosine(const Number& x, AngleUnit unit);
MathResult tangent(const Number& x, AngleUnit unit);
MathResult secant(const Number& x, AngleUnit unit);
MathResult cosecant(const Number& x, AngleUnit unit);
MathResult cotangent(const Number& x, AngleUnit unit);
MathResult arcsine(const Number& x, AngleUnit unit);
MathResult arccosine(const Number& x, AngleUnit unit);
MathResult arctangent(const Number& x, AngleUnit unit);
MathResult arcsecant(const Number& x, AngleUnit unit);
MathResult arccosecant(const Number& x, AngleUnit unit);
MathResult arccotangent(const Number& x, AngleUnit unit);

MathResult hyperbolicSine(const Number& x);
MathResult hyperbolicCosine(const Number& x);
MathResult hyperbolicTangent(const Number& x);
MathResult hyperbolicSecant(const Number& x);
MathResult hyperbolicCosecant(const Number& x);
MathResult hyperbolicCotangent(const Number& x);
MathResult inverseHyperbolicSine(const Number& x);
MathResult inverseHyperbolicCosine(const Number& x);
MathResult inverseHyperbolicTangent(const Number& x);
MathResult inverseHyperbolicSecant(const Number& x);
MathResult inverseHyperbolicCosecant(const Number& x);
MathResult inverseHyperbolicCotangent(const Number& x);

// Decimal degrees to degrees, minutes and seconds written as D.MMSS, and back:
// 1.5 is 1.3 (1 degree, 30 minutes).
MathResult toDegreesMinutesSeconds(const Number& x);
MathResult fromDegreesMinutesSeconds(const Number& x);

// A random number of at least 0 and less than 1, with 32 decimals.
Number random();
} // namespace Math
