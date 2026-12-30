#include "expression.h"

#include <QHash>

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>

namespace
{
constexpr int MAX_DEPTH = 200;
constexpr int GROUP_SIZE = 3;
// More letters without a meaning than these are a name with a typo, not
// parameters written side by side. Fewer still when "(" follows: "lg(x)".
constexpr int MAX_LETTERS_TOGETHER = 2;
constexpr int MAX_LETTERS_BEFORE_PARENTHESIS = 1;
constexpr qint64 PERCENT = 100;
constexpr double PERCENT_FAST = 100.0;
constexpr double HALF_CIRCLE_DEGREES = 180.0;
constexpr double HALF_CIRCLE_GRADIANS = 200.0;
constexpr double NOT_A_NUMBER = std::numeric_limits<double>::quiet_NaN();

constexpr QChar SQUARE_ROOT_SIGN(0x221A);
constexpr QChar SUPERSCRIPT_TWO(0x00B2);
constexpr QChar SUPERSCRIPT_THREE(0x00B3);

using Numbers = std::span<const Number>;
using Doubles = std::span<const double>;

struct Function
{
    const char* name;
    int minArguments;
    int maxArguments;
    MathResult (*exact)(Numbers, AngleUnit);
    double (*fast)(Doubles, AngleUnit);
};

double radiansPerUnit(const AngleUnit unit)
{
    switch (unit)
    {
        case AngleUnit::Degrees:
            return std::numbers::pi / HALF_CIRCLE_DEGREES;

        case AngleUnit::Gradians:
            return std::numbers::pi / HALF_CIRCLE_GRADIANS;

        default:
            return 1.0;
    }
}

double fastFactorial(const double x)
{
    if (x < 0.0 && x == std::floor(x))
    {
        return NOT_A_NUMBER;
    }
    const double value = std::tgamma(x + 1.0);
    // Whole factorials come out exact, not a hair off.
    return x == std::floor(x) ? std::round(value) : value;
}

double fastRoot(const double radicand, const double degree)
{
    if (radicand < 0.0 && std::fmod(degree, 2.0) != 0.0 && degree == std::floor(degree))
    {
        return -std::pow(-radicand, 1.0 / degree);
    }
    return std::pow(radicand, 1.0 / degree);
}

// The table's entries for functions of one number, with and without an angle.
#define PLAIN(name, exactFunction, fastExpression)                                       \
    {name, 1, 1, [](Numbers a, AngleUnit) { return Math::exactFunction(a[0]); },         \
     [](Doubles a, AngleUnit) -> double { const double x = a[0]; return fastExpression; }}
#define OF_ANGLE(name, exactFunction, fastExpression)                                    \
    {name, 1, 1, [](Numbers a, AngleUnit u) { return Math::exactFunction(a[0], u); },    \
     [](Doubles a, AngleUnit u) -> double { const double x = a[0] * radiansPerUnit(u); return fastExpression; }}
#define TO_ANGLE(name, exactFunction, fastExpression)                                    \
    {name, 1, 1, [](Numbers a, AngleUnit u) { return Math::exactFunction(a[0], u); },    \
     [](Doubles a, AngleUnit u) -> double { const double x = a[0]; return (fastExpression) / radiansPerUnit(u); }}

const Function FUNCTIONS[] = {
    OF_ANGLE("sin", sine, std::sin(x)),
    OF_ANGLE("cos", cosine, std::cos(x)),
    OF_ANGLE("tan", tangent, std::tan(x)),
    OF_ANGLE("sec", secant, 1.0 / std::cos(x)),
    OF_ANGLE("csc", cosecant, 1.0 / std::sin(x)),
    OF_ANGLE("cot", cotangent, std::cos(x) / std::sin(x)),
    TO_ANGLE("asin", arcsine, std::asin(x)),
    TO_ANGLE("acos", arccosine, std::acos(x)),
    TO_ANGLE("atan", arctangent, std::atan(x)),
    TO_ANGLE("asec", arcsecant, std::acos(1.0 / x)),
    TO_ANGLE("acsc", arccosecant, std::asin(1.0 / x)),
    TO_ANGLE("acot", arccotangent, x == 0.0 ? std::numbers::pi / 2.0 : std::atan(1.0 / x)),
    PLAIN("sinh", hyperbolicSine, std::sinh(x)),
    PLAIN("cosh", hyperbolicCosine, std::cosh(x)),
    PLAIN("tanh", hyperbolicTangent, std::tanh(x)),
    PLAIN("sech", hyperbolicSecant, 1.0 / std::cosh(x)),
    PLAIN("csch", hyperbolicCosecant, 1.0 / std::sinh(x)),
    PLAIN("coth", hyperbolicCotangent, 1.0 / std::tanh(x)),
    PLAIN("asinh", inverseHyperbolicSine, std::asinh(x)),
    PLAIN("acosh", inverseHyperbolicCosine, std::acosh(x)),
    PLAIN("atanh", inverseHyperbolicTangent, std::atanh(x)),
    PLAIN("asech", inverseHyperbolicSecant, std::acosh(1.0 / x)),
    PLAIN("acsch", inverseHyperbolicCosecant, std::asinh(1.0 / x)),
    PLAIN("acoth", inverseHyperbolicCotangent, std::atanh(1.0 / x)),
    PLAIN("sqrt", squareRoot, std::sqrt(x)),
    PLAIN("cbrt", cubeRoot, std::cbrt(x)),
    PLAIN("exp", exponential, std::exp(x)),
    PLAIN("ln", naturalLogarithm, x > 0.0 ? std::log(x) : NOT_A_NUMBER),
    PLAIN("abs", absolute, std::fabs(x)),
    PLAIN("floor", floor, std::floor(x)),
    PLAIN("ceil", ceiling, std::ceil(x)),
    PLAIN("round", round, std::round(x)),
    PLAIN("fact", factorial, fastFactorial(x)),
    {"log", 1, 2,
     [](Numbers a, AngleUnit)
     {
         return a.size() == 1 ? Math::commonLogarithm(a[0]) : Math::logarithm(a[0], a[1]);
     },
     [](Doubles a, AngleUnit) -> double
     {
         if (a[0] <= 0.0)
         {
             return NOT_A_NUMBER;
         }
         return a.size() == 1 ? std::log10(a[0]) : std::log(a[0]) / std::log(a[1]);
     }},
    {"root", 2, 2, [](Numbers a, AngleUnit) { return Math::root(a[0], a[1]); },
     [](Doubles a, AngleUnit) -> double { return fastRoot(a[0], a[1]); }},
    {"min", 2, 2, [](Numbers a, AngleUnit) -> MathResult { return a[0] < a[1] ? a[0] : a[1]; },
     [](Doubles a, AngleUnit) -> double { return std::fmin(a[0], a[1]); }},
    {"max", 2, 2, [](Numbers a, AngleUnit) -> MathResult { return a[0] > a[1] ? a[0] : a[1]; },
     [](Doubles a, AngleUnit) -> double { return std::fmax(a[0], a[1]); }},
};

#undef PLAIN
#undef OF_ANGLE
#undef TO_ANGLE

// Other spellings of the functions above.
struct Alias
{
    const char* name;
    const char* function;
};
constexpr Alias ALIASES[] = {
    {"arcsin", "asin"}, {"arccos", "acos"}, {"arctan", "atan"}, {"factorial", "fact"}, {"ceiling", "ceil"},
};

const Number& goldenRatio()
{
    static const Number value = *Math::divide(*Math::add(Number(1), *Math::squareRoot(Number(5))), Number(2));
    return value;
}

const QHash<QString, Number>& constants()
{
    static const QHash<QString, Number> table = {
        {QStringLiteral("pi"), Number::pi()},
        {QStringLiteral("\u03C0"), Number::pi()},
        {QStringLiteral("e"), Number::euler()},
        {QStringLiteral("phi"), goldenRatio()},
        {QStringLiteral("\u03C6"), goldenRatio()},
        {QStringLiteral("tau"), *Math::multiply(Number(2), Number::pi())},
        {QStringLiteral("\u03C4"), *Math::multiply(Number(2), Number::pi())},
    };
    return table;
}

int functionIndex(const QString& name)
{
    QString wanted = name;
    for (const Alias& alias : ALIASES)
    {
        if (wanted == QLatin1String(alias.name))
        {
            wanted = QLatin1String(alias.function);
        }
    }
    for (int i = 0; i < static_cast<int>(std::size(FUNCTIONS)); ++i)
    {
        if (wanted == QLatin1String(FUNCTIONS[i].name))
        {
            return i;
        }
    }
    return -1;
}

enum class TokenKind { Number, Function, Constant, Parameter, Variable, Symbol, End };

struct Token
{
    TokenKind kind = TokenKind::End;
    QString text;  // the symbol, always one of + - * / ^ % ! ( ) , r (square root) m (mod)
    Number number; // for Number and Constant
    int index = 0; // for Function, Parameter and Variable
};

constexpr QChar ROOT_SYMBOL = QLatin1Char('r');
constexpr QChar MOD_SYMBOL = QLatin1Char('m');
} // namespace

// Recursive descent, writing each part down as it is understood.
class ExpressionParser
{
public:
    using ParseError = Expression::ParseError;
    using Kind = Expression::ParseErrorKind;
    using Code = Expression::Code;
    using Step = Expression::Step;

    ExpressionParser(const QString& text, const QStringList& variables, const QLocale& locale,
                     const Expression::Letters letters)
        : m_text(text), m_variables(variables), m_locale(locale), m_letters(letters)
    {
    }

    std::expected<Expression, ParseError> run()
    {
        if (tokenize() == false)
        {
            return std::unexpected(m_error);
        }
        if (m_tokens.size() == 1)
        {
            return std::unexpected(ParseError{Kind::Empty, QString()});
        }
        if (parseSum() == false)
        {
            return std::unexpected(m_error);
        }
        if (current().kind != TokenKind::End)
        {
            return std::unexpected(ParseError{Kind::Syntax, QString()});
        }
        return std::move(m_result);
    }

private:
    bool fail(const Kind kind, const QString& detail = QString())
    {
        m_error = {kind, detail};
        return false;
    }

    // Something else was expected here: more of it, when the text just ends.
    bool failHere()
    {
        return fail(current().kind == TokenKind::End ? Kind::Incomplete : Kind::Syntax);
    }

    // -- Tokens -------------------------------------------------------------

    bool tokenize()
    {
        const QChar point = m_locale.decimalPoint().at(0);
        // In "1,5" locales the comma belongs to numbers, so arguments are
        // separated by semicolons there; those work everywhere.
        const bool commaIsPoint = point == QLatin1Char(',');
        qsizetype i = 0;
        int callDepth = 0;
        while (i < m_text.size())
        {
            const QChar c = m_text.at(i);
            if (c.isSpace() == true)
            {
                ++i;
                continue;
            }
            if (c.isDigit() == true || ((c == QLatin1Char('.') || c == point) && nextIsDigit(i + 1) == true))
            {
                if (readNumber(i, point, callDepth > 0) == false) return false;
                continue;
            }
            if (c.isLetter() == true)
            {
                if (readNames(i) == false) return false;
                continue;
            }
            if (c == SUPERSCRIPT_TWO || c == SUPERSCRIPT_THREE)
            {
                addSymbol(QLatin1Char('^'));
                Token exponent;
                exponent.kind = TokenKind::Number;
                exponent.number = Number(c == SUPERSCRIPT_TWO ? 2 : 3);
                m_tokens.push_back(exponent);
                ++i;
                continue;
            }

            QChar symbol = c;
            if (c == QChar(0x00D7) || c == QChar(0x22C5) || c == QChar(0x00B7))
            {
                symbol = QLatin1Char('*');
            }
            else if (c == QChar(0x00F7))
            {
                symbol = QLatin1Char('/');
            }
            else if (c == QChar(0x2212))
            {
                symbol = QLatin1Char('-');
            }
            else if (c == SQUARE_ROOT_SIGN)
            {
                symbol = ROOT_SYMBOL;
            }
            else if (c == QLatin1Char(';') || (c == QLatin1Char(',') && commaIsPoint == false))
            {
                symbol = QLatin1Char(',');
            }
            else if (QStringLiteral("+-*/^%!()").contains(c) == false)
            {
                return fail(Kind::Syntax, QString(c));
            }

            if (symbol == QLatin1Char('*') && i + 1 < m_text.size() && m_text.at(i + 1) == QLatin1Char('*'))
            {
                symbol = QLatin1Char('^'); // 2**3
                ++i;
            }
            if (symbol == QLatin1Char('('))
            {
                // Only inside a call can a comma separate arguments.
                const bool isCall = m_tokens.empty() == false && m_tokens.back().kind == TokenKind::Function;
                callDepth = isCall == true || callDepth > 0 ? callDepth + 1 : 0;
            }
            else if (symbol == QLatin1Char(')') && callDepth > 0)
            {
                --callDepth;
            }
            addSymbol(symbol);
            ++i;
        }
        m_tokens.push_back(Token());
        return true;
    }

    void addSymbol(const QChar symbol)
    {
        Token token;
        token.kind = TokenKind::Symbol;
        token.text = QString(symbol);
        m_tokens.push_back(token);
    }

    [[nodiscard]] bool nextIsDigit(const qsizetype at) const
    {
        return at < m_text.size() && m_text.at(at).isDigit() == true;
    }

    // Whether a group separator at `at` really groups digits: exactly three
    // follow it.
    [[nodiscard]] bool isGrouping(const qsizetype at) const
    {
        for (qsizetype i = 1; i <= GROUP_SIZE; ++i)
        {
            if (nextIsDigit(at + i) == false) return false;
        }
        return nextIsDigit(at + GROUP_SIZE + 1) == false;
    }

    bool readNumber(qsizetype& i, const QChar point, const bool inCall)
    {
        const QString separator = m_locale.groupSeparator();
        const QChar group = separator.isEmpty() == true ? QChar() : separator.at(0);
        QString digits;
        bool hasPoint = false;
        while (i < m_text.size())
        {
            const QChar c = m_text.at(i);
            if (c.isDigit() == true)
            {
                digits += QString::number(c.digitValue());
            }
            else if (hasPoint == false && group.isNull() == false && c == group
                     && (inCall == false || c != QLatin1Char(',')) && isGrouping(i) == true)
            {
                // 1,234: skipped
            }
            else if (hasPoint == false && (c == point || c == QLatin1Char('.')))
            {
                digits += QLatin1Char('.');
                hasPoint = true;
            }
            else
            {
                break;
            }
            ++i;
        }
        // 1.5e-3, but not the 2e of "2e + 1", which is 2 times e.
        if (i < m_text.size() && m_text.at(i).toLower() == QLatin1Char('e'))
        {
            const bool isSigned = i + 1 < m_text.size()
                && (m_text.at(i + 1) == QLatin1Char('+') || m_text.at(i + 1) == QLatin1Char('-'));
            if (nextIsDigit(isSigned == true ? i + 2 : i + 1) == true)
            {
                digits += QLatin1Char('e');
                ++i;
                while (i < m_text.size() && (m_text.at(i).isDigit() == true || digits.endsWith(QLatin1Char('e'))))
                {
                    const QChar c = m_text.at(i);
                    digits += c.isDigit() == true ? QString::number(c.digitValue()) : QString(c);
                    ++i;
                }
            }
        }
        const std::optional<Number> value = Number::fromString(digits);
        if (value.has_value() == false)
        {
            return fail(Kind::Syntax, digits);
        }
        Token token;
        token.kind = TokenKind::Number;
        token.number = *value;
        m_tokens.push_back(token);
        return true;
    }

    // Splits a run of letters into the names in it: "xsin" is x times sin.
    bool readNames(qsizetype& i)
    {
        qsizetype end = i;
        while (end < m_text.size() && m_text.at(end).isLetterOrNumber() == true
               && m_text.at(end) != SUPERSCRIPT_TWO && m_text.at(end) != SUPERSCRIPT_THREE)
        {
            ++end;
        }
        const QString run = m_text.sliced(i, end - i);
        qsizetype length = run.size();
        while (length > 0)
        {
            Token token;
            if (lookUp(run.first(length), token) == true)
            {
                m_tokens.push_back(token);
                i += length;
                return true;
            }
            --length;
        }
        if (m_letters == Expression::Letters::Unknown || isParameter(run.at(0)) == false
            || looksLikeAName(i, end) == true)
        {
            return fail(Kind::UnknownName, run);
        }
        const QString name = run.first(1);
        if (m_result.m_parameters.contains(name) == false)
        {
            m_result.m_parameters.append(name);
        }
        Token token;
        token.kind = TokenKind::Parameter;
        token.index = static_cast<int>(m_result.m_parameters.indexOf(name));
        m_tokens.push_back(token);
        ++i;
        return true;
    }

    [[nodiscard]] bool isParameter(const QChar letter) const
    {
        const QChar lower = letter.toLower();
        // An "X" where there is an "x" is a typo.
        return lower >= QLatin1Char('a') && lower <= QLatin1Char('z')
            && m_variables.contains(QString(lower)) == false;
    }

    // Whether the letters around `at`, which mean nothing one by one, are a
    // misspelled name. `end` is where the run of letters ends.
    [[nodiscard]] bool looksLikeAName(const qsizetype at, const qsizetype end) const
    {
        qsizetype first = at;
        while (first > 0 && m_text.at(first - 1).isLetter() == true)
        {
            --first;
        }
        int letters = 0;
        qsizetype i = first;
        while (i < end)
        {
            Token token;
            qsizetype length = end - i;
            while (length > 0 && lookUp(m_text.sliced(i, length), token) == false)
            {
                --length;
            }
            letters += length == 0 && m_text.at(i).isLetter() == true ? 1 : 0;
            i += qMax<qsizetype>(length, 1);
        }
        const bool opens = end < m_text.size() && m_text.at(end) == QLatin1Char('(');
        return letters > (opens == true ? MAX_LETTERS_BEFORE_PARENTHESIS : MAX_LETTERS_TOGETHER);
    }

    bool lookUp(const QString& name, Token& token) const
    {
        const qsizetype variable = m_variables.indexOf(name);
        if (variable >= 0)
        {
            token.kind = TokenKind::Variable;
            token.index = static_cast<int>(variable);
            return true;
        }
        const QString lower = name.toLower();
        if (lower == QLatin1String("mod"))
        {
            token.kind = TokenKind::Symbol;
            token.text = QString(MOD_SYMBOL);
            return true;
        }
        const int function = functionIndex(lower);
        if (function >= 0)
        {
            token.kind = TokenKind::Function;
            token.index = function;
            return true;
        }
        const auto constant = constants().constFind(lower);
        if (constant != constants().constEnd())
        {
            token.kind = TokenKind::Constant;
            token.number = *constant;
            return true;
        }
        return false;
    }

    // -- Grammar ------------------------------------------------------------

    [[nodiscard]] const Token& current() const { return m_tokens[m_at]; }

    [[nodiscard]] bool isSymbol(const QChar symbol) const
    {
        return current().kind == TokenKind::Symbol && current().text.at(0) == symbol;
    }

    bool accept(const QChar symbol)
    {
        if (isSymbol(symbol) == false) return false;
        ++m_at;
        return true;
    }

    void emitStep(const Code code)
    {
        Step step;
        step.code = code;
        m_result.m_steps.push_back(std::move(step));
    }

    void emitConstant(const Number& value)
    {
        Step step;
        step.code = Code::Constant;
        step.constant = value;
        step.fastConstant = value.toDouble();
        m_result.m_steps.push_back(std::move(step));
    }

    // Whether what was just read is nothing but a percentage, "10%".
    [[nodiscard]] bool endsWithPercent() const
    {
        return m_result.m_steps.empty() == false && m_result.m_steps.back().code == Code::Percent;
    }

    [[nodiscard]] bool startsOperand() const
    {
        const Token& token = current();
        if (token.kind == TokenKind::End) return false;
        if (token.kind != TokenKind::Symbol) return true;
        return isSymbol(QLatin1Char('(')) == true || isSymbol(ROOT_SYMBOL) == true;
    }

    bool parseSum()
    {
        if (++m_depth > MAX_DEPTH) return fail(Kind::Syntax);
        if (parseProduct() == false) return false;
        while (isSymbol(QLatin1Char('+')) == true || isSymbol(QLatin1Char('-')) == true)
        {
            const bool adds = isSymbol(QLatin1Char('+'));
            ++m_at;
            const size_t before = m_result.m_steps.size();
            if (parseProduct() == false) return false;
            // A lone "10%" takes its share of the left side. Two steps: the
            // number and the percentage.
            if (endsWithPercent() == true && m_result.m_steps.size() == before + 2)
            {
                m_result.m_steps.pop_back();
                emitStep(adds == true ? Code::AddPercent : Code::SubtractPercent);
            }
            else
            {
                emitStep(adds == true ? Code::Add : Code::Subtract);
            }
        }
        --m_depth;
        return true;
    }

    bool parseProduct()
    {
        if (parseSigned() == false) return false;
        while (true)
        {
            Code code = Code::Multiply;
            if (accept(QLatin1Char('*')) == true)
            {
                code = Code::Multiply;
            }
            else if (accept(QLatin1Char('/')) == true)
            {
                code = Code::Divide;
            }
            else if (accept(MOD_SYMBOL) == true)
            {
                code = Code::Modulo;
            }
            else if (isSymbol(QLatin1Char('%')) == true)
            {
                ++m_at; // parsePostfix() left it here, so an operand follows
                code = Code::Modulo;
            }
            else if (startsOperand() == false)
            {
                return true;
            }
            if (parseSigned() == false) return false;
            emitStep(code);
        }
    }

    bool parseSigned()
    {
        if (++m_depth > MAX_DEPTH) return fail(Kind::Syntax);
        bool negative = false;
        while (isSymbol(QLatin1Char('-')) == true || isSymbol(QLatin1Char('+')) == true)
        {
            negative = isSymbol(QLatin1Char('-')) == true ? negative == false : negative;
            ++m_at;
        }
        if (parsePower() == false) return false;
        if (negative == true)
        {
            emitStep(Code::Negate);
        }
        --m_depth;
        return true;
    }

    // Right to left, and above a sign on its left: -2^2 is -4, 2^3^2 is 2^9.
    bool parsePower()
    {
        if (parsePostfix() == false) return false;
        if (accept(QLatin1Char('^')) == false) return true;
        if (parseSigned() == false) return false;
        emitStep(Code::Power);
        return true;
    }

    bool parsePostfix()
    {
        if (parsePrimary() == false) return false;
        while (true)
        {
            if (accept(QLatin1Char('!')) == true)
            {
                emitStep(Code::Factorial);
                continue;
            }
            if (isSymbol(QLatin1Char('%')) == true)
            {
                ++m_at;
                if (startsOperand() == true)
                {
                    --m_at; // "10 % 3" is a remainder: parseProduct() takes it
                    return true;
                }
                emitStep(Code::Percent);
                continue;
            }
            return true;
        }
    }

    bool parsePrimary()
    {
        const Token token = current();
        switch (token.kind)
        {
            case TokenKind::Number:
            case TokenKind::Constant:
                ++m_at;
                emitConstant(token.number);
                return true;

            case TokenKind::Variable:
            {
                ++m_at;
                Step step;
                step.code = Code::Variable;
                step.index = token.index;
                m_result.m_steps.push_back(std::move(step));
                return true;
            }

            case TokenKind::Parameter:
                ++m_at;
                emitConstant(Number(1));
                m_result.m_steps.back().code = Code::Parameter;
                m_result.m_steps.back().index = token.index;
                return true;

            case TokenKind::Function:
                ++m_at;
                return parseCall(token.index);

            default:
                break;
        }
        if (accept(ROOT_SYMBOL) == true)
        {
            return parseCall(functionIndex(QStringLiteral("sqrt")));
        }
        if (accept(QLatin1Char('(')) == true)
        {
            if (parseSum() == false) return false;
            return parseClosing();
        }
        return failHere();
    }

    // The end of the text closes everything still open.
    bool parseClosing()
    {
        if (accept(QLatin1Char(')')) == true || current().kind == TokenKind::End) return true;
        return fail(Kind::Syntax);
    }

    bool parseCall(const int index)
    {
        const Function& function = FUNCTIONS[index];
        int count = 1;
        if (accept(QLatin1Char('(')) == true)
        {
            if (parseSum() == false) return false;
            while (accept(QLatin1Char(',')) == true)
            {
                if (parseSum() == false) return false;
                ++count;
            }
            if (parseClosing() == false) return false;
        }
        else
        {
            // "sin 30" and "√9": the function of what directly follows.
            if (++m_depth > MAX_DEPTH) return fail(Kind::Syntax);
            if (parsePower() == false) return false;
            --m_depth;
        }
        if (count < function.minArguments)
        {
            return fail(current().kind == TokenKind::End ? Kind::Incomplete : Kind::Syntax);
        }
        if (count > function.maxArguments)
        {
            return fail(Kind::Syntax);
        }
        Step step;
        step.code = Code::Call;
        step.index = index;
        step.arguments = count;
        m_result.m_steps.push_back(std::move(step));
        return true;
    }

    QString m_text;
    QStringList m_variables;
    QLocale m_locale;
    Expression::Letters m_letters;
    std::vector<Token> m_tokens;
    size_t m_at = 0;
    int m_depth = 0;
    ParseError m_error;
    Expression m_result;
};

// static
std::expected<Expression, Expression::ParseError> Expression::parse(const QString& text, const QStringList& variables,
                                                                    const QLocale& locale, const Letters letters)
{
    return ExpressionParser(text, variables, locale, letters).run();
}

// static
QStringList Expression::functionNames()
{
    QStringList names;
    for (const Function& function : FUNCTIONS)
    {
        names.append(QString::fromLatin1(function.name));
    }
    names.sort();
    return names;
}

bool Expression::usesVariable(const int index) const
{
    return std::ranges::any_of(m_steps, [index](const Step& step)
    {
        return step.code == Code::Variable && step.index == index;
    });
}

void Expression::setParameter(const QString& name, const double value)
{
    const qsizetype index = m_parameters.indexOf(name);
    const std::optional<Number> exact = Number::fromString(QString::number(value, 'g', QLocale::FloatingPointShortest));
    for (Step& step : m_steps)
    {
        if (step.code != Code::Parameter || step.index != index) continue;
        step.fastConstant = value;
        step.constant = exact.value_or(Number(0));
    }
}

MathResult Expression::evaluate(const AngleUnit unit, const std::span<const Number> variables) const
{
    std::vector<Number> stack;
    for (const Step& step : m_steps)
    {
        if (step.code == Code::Constant || step.code == Code::Parameter)
        {
            stack.push_back(step.constant);
            continue;
        }
        if (step.code == Code::Variable)
        {
            if (static_cast<size_t>(step.index) >= variables.size())
            {
                return std::unexpected(MathError::InvalidInput);
            }
            stack.push_back(variables[step.index]);
            continue;
        }

        size_t taken = 2;
        if (step.code == Code::Negate || step.code == Code::Factorial || step.code == Code::Percent)
        {
            taken = 1;
        }
        else if (step.code == Code::Call)
        {
            taken = static_cast<size_t>(step.arguments);
        }
        const Numbers arguments(stack.data() + (stack.size() - taken), taken);
        MathResult result = std::unexpected(MathError::InvalidInput);
        switch (step.code)
        {
            case Code::Add:
                result = Math::add(arguments[0], arguments[1]);
                break;

            case Code::Subtract:
                result = Math::subtract(arguments[0], arguments[1]);
                break;

            case Code::Multiply:
                result = Math::multiply(arguments[0], arguments[1]);
                break;

            case Code::Divide:
                result = Math::divide(arguments[0], arguments[1]);
                break;

            case Code::Modulo:
                result = Math::modulo(arguments[0], arguments[1]);
                break;

            case Code::Power:
                result = Math::power(arguments[0], arguments[1]);
                break;

            case Code::Negate:
                result = Math::negate(arguments[0]);
                break;

            case Code::Factorial:
                result = Math::factorial(arguments[0]);
                break;

            case Code::Percent:
                result = Math::divide(arguments[0], Number(PERCENT));
                break;

            case Code::AddPercent:
            case Code::SubtractPercent:
            {
                const MathResult share = Math::multiply(arguments[0], *Math::divide(arguments[1], Number(PERCENT)));
                if (share.has_value() == false)
                {
                    return share;
                }
                result = step.code == Code::AddPercent ? Math::add(arguments[0], *share)
                                                       : Math::subtract(arguments[0], *share);
                break;
            }

            case Code::Call:
                result = FUNCTIONS[step.index].exact(arguments, unit);
                break;

            default:
                break;
        }
        if (result.has_value() == false)
        {
            return result;
        }
        stack.resize(stack.size() - taken);
        stack.push_back(std::move(*result));
    }
    if (stack.size() != 1)
    {
        return std::unexpected(MathError::InvalidInput);
    }
    return stack.front();
}

double Expression::evaluateFast(const AngleUnit unit, const std::span<const double> variables) const
{
    // Kept between calls: a graph evaluates tens of thousands of points.
    thread_local std::vector<double> stack;
    stack.clear();
    for (const Step& step : m_steps)
    {
        switch (step.code)
        {
            case Code::Constant:
            case Code::Parameter:
                stack.push_back(step.fastConstant);
                continue;

            case Code::Variable:
                stack.push_back(static_cast<size_t>(step.index) < variables.size() ? variables[step.index]
                                                                                    : NOT_A_NUMBER);
                continue;

            case Code::Negate:
                stack.back() = -stack.back();
                continue;

            case Code::Factorial:
                stack.back() = fastFactorial(stack.back());
                continue;

            case Code::Percent:
                stack.back() /= PERCENT_FAST;
                continue;

            case Code::Call:
            {
                const size_t taken = static_cast<size_t>(step.arguments);
                const Doubles arguments(stack.data() + (stack.size() - taken), taken);
                const double value = FUNCTIONS[step.index].fast(arguments, unit);
                stack.resize(stack.size() - taken);
                stack.push_back(value);
                continue;
            }

            default:
                break;
        }

        const double right = stack.back();
        stack.pop_back();
        double& left = stack.back();
        switch (step.code)
        {
            case Code::Add:
                left += right;
                break;

            case Code::Subtract:
                left -= right;
                break;

            case Code::Multiply:
                left *= right;
                break;

            case Code::Divide:
                left /= right;
                break;

            case Code::Modulo:
                left = std::fmod(left, right);
                break;

            case Code::Power:
                left = left < 0.0 && right != std::floor(right) ? fastRoot(left, std::round(1.0 / right) == 1.0 / right
                                                                                     ? 1.0 / right : NOT_A_NUMBER)
                                                                : std::pow(left, right);
                break;

            case Code::AddPercent:
                left += left * right / PERCENT_FAST;
                break;

            case Code::SubtractPercent:
                left -= left * right / PERCENT_FAST;
                break;

            default:
                break;
        }
    }
    return stack.size() == 1 ? stack.front() : NOT_A_NUMBER;
}
