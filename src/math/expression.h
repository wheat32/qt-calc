#pragma once

// expression.h
// Reads a whole typed expression, "2*(3+4)^2" or "sin(x)/x", and evaluates
// it: with a Number's full precision for the Expression mode, or with plain
// doubles for the many points of a graph.
//
// What it understands:
//   + - * / ^ mod, also as × ÷ − ² ³, and % as a percentage ("80 + 10%" is
//   88) or, between two values, as the remainder
//   ! for factorials, √ for square roots, and parentheses; the closing ones at
//   the end may be missing
//   implicit multiplication: 2pi, 3(4+5), 2sin(x)
//   the functions of functionNames(), and pi, e, phi and tau

#include <QLocale>
#include <QString>
#include <QStringList>

#include <expected>
#include <span>
#include <vector>

#include "number.h"

class Expression
{
public:
    enum class ParseErrorKind
    {
        Empty,       // nothing was typed
        Incomplete,  // "2 +": more is expected
        Syntax,      // "2 + * 3"
        UnknownName, // "foo(2)"; ParseError::detail is the name
    };
    struct ParseError
    {
        ParseErrorKind kind = ParseErrorKind::Syntax;
        QString detail;
    };

    // `variables` are the names that stand for values given to evaluate(), in
    // the same order.
    static std::expected<Expression, ParseError> parse(const QString& text, const QStringList& variables = {},
                                                       const QLocale& locale = QLocale::c());

    // Every function that can be called, sorted.
    static QStringList functionNames();

    [[nodiscard]] MathResult evaluate(AngleUnit unit, std::span<const Number> variables = {}) const;
    // Not a number (NaN) where the expression has no value.
    [[nodiscard]] double evaluateFast(AngleUnit unit, std::span<const double> variables = {}) const;

    // Whether the value depends on the variable at `index`.
    [[nodiscard]] bool usesVariable(int index) const;

private:
    friend class ExpressionParser;

    enum class Code
    {
        Constant,
        Variable,
        Add,
        Subtract,
        Multiply,
        Divide,
        Modulo,
        Power,
        Negate,
        Factorial,
        Percent,         // b% on its own: b / 100
        AddPercent,      // a + b%: a + a * b / 100
        SubtractPercent, // a - b%
        Call,
    };
    // One step of the expression in postfix order: values are pushed, and
    // operations replace the values they take with their result.
    struct Step
    {
        Code code = Code::Constant;
        Number constant;
        double fastConstant = 0.0;
        int index = 0;     // the variable, or the function in the table
        int arguments = 0; // for Call
    };

    std::vector<Step> m_steps;
};
