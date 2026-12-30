#pragma once

// calculatorEngine.h
// The keys of the Standard and Scientific modes. Standard works from left to
// right like the calculator on a desk (2 + 3 × 4 is 20); Scientific follows
// the order of operations (14).

#include <QLocale>

#include "../math/numberFormat.h"
#include "infixEngine.h"

enum class CalcOperator { Add, Subtract, Multiply, Divide, Modulo, Power, Root, LogBase };

enum class CalcFunction
{
    Square,
    Cube,
    SquareRoot,
    CubeRoot,
    Reciprocal,
    Absolute,
    Factorial,
    PowerOfTen,
    PowerOfTwo,
    Exponential,
    CommonLogarithm,
    NaturalLogarithm,
    Floor,
    Ceiling,
    ToDms,
    FromDms,
    Sine,
    Cosine,
    Tangent,
    Secant,
    Cosecant,
    Cotangent,
    ArcSine,
    ArcCosine,
    ArcTangent,
    ArcSecant,
    ArcCosecant,
    ArcCotangent,
    SineH,
    CosineH,
    TangentH,
    SecantH,
    CosecantH,
    CotangentH,
    ArcSineH,
    ArcCosineH,
    ArcTangentH,
    ArcSecantH,
    ArcCosecantH,
    ArcCotangentH,
};

class CalculatorEngine : public InfixEngine<Number, CalcOperator>
{
public:
    enum class Order { LeftToRight, Precedence };

    static constexpr int STANDARD_DIGITS   = 16;
    static constexpr int SCIENTIFIC_DIGITS = 32;

    explicit CalculatorEngine(Order order, const QLocale& locale = QLocale());

    void setAngleUnit(const AngleUnit unit) { m_angleUnit = unit; }
    [[nodiscard]] AngleUnit angleUnit() const { return m_angleUnit; }
    // Decimal places of results; NumberFormat::Options::AUTO_DECIMALS for all.
    void setDecimals(const int decimals) { m_format.decimals = decimals; }
    // Whether results are always shown as 1.5e+3 (the F-E key).
    void setScientificNotation(const bool on) { m_format.scientific = on; }
    [[nodiscard]] bool scientificNotation() const { return m_format.scientific; }

    // What the display shows: the number being typed or the result. Meaningless
    // while there is an error().
    [[nodiscard]] QString displayText() const;
    // Any number the way this engine's results are shown.
    [[nodiscard]] QString formatted(const Number& value) const;

    void digit(int digit);
    void decimalPoint();
    void exponent();
    void toggleSign();
    void backspace();
    // Takes the operand as a percentage: of the first operand after + and -
    // (100 + 10% adds 10), otherwise as hundredths.
    void percent();
    void apply(CalcFunction function);
    // A named number such as pi, shown in the expression by its name.
    void insertConstant(const Number& value, const QString& name);
    // Reads a number from the clipboard; returns whether there was one.
    bool paste(const QString& text);

protected:
    Result apply(CalcOperator op, const Number& a, const Number& b) const override;
    [[nodiscard]] int precedence(CalcOperator op) const override;
    [[nodiscard]] QString symbol(CalcOperator op) const override;
    [[nodiscard]] CalcOperator multiplication() const override { return CalcOperator::Multiply; }
    [[nodiscard]] QString operandText(const Number& value) const override;

private:
    // Starts typing a new number unless one is being typed already.
    void beginEntry();
    void entryChanged();

    Order m_order;
    QLocale m_locale;
    AngleUnit m_angleUnit = AngleUnit::Degrees;
    NumberFormat::Options m_format;
};
