#include <QtTest/QtTest>

#include <cmath>

#include "math/expression.h"
#include "math/numberFormat.h"

namespace
{
const QLocale US(QLocale::English, QLocale::UnitedStates);
const QLocale GERMANY(QLocale::German, QLocale::Germany);

using Kind = Expression::ParseErrorKind;
} // namespace

class TstExpression : public QObject
{
    Q_OBJECT

private slots:
    void evaluate_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<QString>("expected");
        QTest::newRow("precedence") << "2+3*4" << "14";
        QTest::newRow("parentheses") << "2*(3+4)^2" << "98";
        QTest::newRow("typographic signs") << "6\u00D77\u22122\u00F72" << "41";
        QTest::newRow("power is right associative") << "2^3^2" << "512";
        QTest::newRow("sign below power") << "-2^2" << "-4";
        QTest::newRow("negative exponent") << "2^-2" << "0.25";
        QTest::newRow("double star") << "2**10" << "1,024";
        QTest::newRow("superscripts") << "3\u00B2+2\u00B3" << "17";
        QTest::newRow("implicit multiplication") << "2(3+4)" << "14";
        QTest::newRow("implicit groups") << "(1+2)(3+4)" << "21";
        QTest::newRow("implicit constant") << "2pi" << "6.283185307179586";
        QTest::newRow("missing closing parentheses") << "2*(3+(4" << "14";
        QTest::newRow("factorial") << "5!+1" << "121";
        QTest::newRow("percent of the left side") << "80+10%" << "88";
        QTest::newRow("percent off") << "80-10%" << "72";
        QTest::newRow("percent of a product") << "200*10%" << "20";
        QTest::newRow("percent as part of a term") << "80+10%*2" << "80.2";
        QTest::newRow("remainder sign") << "10 % 3" << "1";
        QTest::newRow("mod") << "10 mod 4" << "2";
        QTest::newRow("function") << "sqrt(16)+abs(-3)" << "7";
        QTest::newRow("function without parentheses") << "\u221A9+1" << "4";
        QTest::newRow("sine in degrees") << "sin(30)" << "0.5";
        QTest::newRow("sine without parentheses") << "sin 30" << "0.5";
        QTest::newRow("two arguments") << "log(8, 2)+root(27,3)" << "6";
        QTest::newRow("alias") << "arcsin(1)" << "90";
        QTest::newRow("case") << "SQRT(4)" << "2";
        QTest::newRow("grouped number") << "1,234+1" << "1,235";
        QTest::newRow("exponent") << "1.5e3" << "1,500";
        QTest::newRow("e as a number") << "2e+1-2e+1" << "0";
        QTest::newRow("times e") << "2e" << "5.43656365691809";
        QTest::newRow("exact thirds") << "1/3*3-1" << "0";
    }

    void evaluate()
    {
        QFETCH(const QString, text);
        QFETCH(const QString, expected);
        const auto expression = Expression::parse(text, {}, US);
        QVERIFY2(expression.has_value(), qPrintable(text));
        const MathResult result = expression->evaluate(AngleUnit::Degrees);
        QVERIFY(result.has_value());
        QCOMPARE(NumberFormat::format(*result, NumberFormat::Options(), US), expected);
        // The fast path has to agree.
        QVERIFY(std::abs(expression->evaluateFast(AngleUnit::Degrees) - result->toDouble())
                <= 1e-9 * std::max(1.0, std::abs(result->toDouble())));
    }

    void parse_errors_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<Expression::ParseErrorKind>("kind");
        QTest::newRow("empty") << "  " << Kind::Empty;
        QTest::newRow("ends early") << "2+" << Kind::Incomplete;
        QTest::newRow("open call") << "sin(" << Kind::Incomplete;
        QTest::newRow("missing argument") << "root(27" << Kind::Incomplete;
        QTest::newRow("two operators") << "2*/3" << Kind::Syntax;
        QTest::newRow("extra parenthesis") << "2)" << Kind::Syntax;
        QTest::newRow("too many arguments") << "sin(1,2)" << Kind::Syntax;
        QTest::newRow("unknown character") << "2#3" << Kind::Syntax;
        QTest::newRow("unknown name") << "foo(2)" << Kind::UnknownName;
        QTest::newRow("too deep") << QString(500, QLatin1Char('(')) + QStringLiteral("1") << Kind::Syntax;
    }

    void parse_errors()
    {
        QFETCH(const QString, text);
        QFETCH(const Expression::ParseErrorKind, kind);
        const auto expression = Expression::parse(text, {}, US);
        QVERIFY(expression.has_value() == false);
        QCOMPARE(expression.error().kind, kind);
    }

    void parse_commaLocale_readsCommaAsDecimalPoint()
    {
        const auto expression = Expression::parse(QStringLiteral("1.234,5+max(1,5;2)"), {}, GERMANY);
        QVERIFY(expression.has_value());
        QVERIFY(*expression->evaluate(AngleUnit::Degrees) == *Number::fromString(QStringLiteral("1236.5")));
    }

    void parse_localeWithOwnDigits_readsThem()
    {
        const QLocale persian(QLocale::Persian, QLocale::Iran);
        const auto expression = Expression::parse(QStringLiteral("۱٬۲۳۴٫۵ × 2 + ۱e۲"), {}, persian);
        QVERIFY(expression.has_value());
        QCOMPARE(expression->evaluateFast(AngleUnit::Radians, {}), 2569.0);
    }

    void variables_areSplitFromNames()
    {
        const auto expression = Expression::parse(QStringLiteral("2xsin(x)+y"), {QStringLiteral("x"), QStringLiteral("y")});
        QVERIFY(expression.has_value());
        QVERIFY(expression->usesVariable(0));
        QVERIFY(expression->usesVariable(1));
        const double values[] = {1.0, 3.0};
        QCOMPARE(expression->evaluateFast(AngleUnit::Radians, values), 2.0 * std::sin(1.0) + 3.0);
    }

    void letters_areParametersWhenWanted_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<QStringList>("letters");
        QTest::addColumn<double>("value"); // with x = 3 and every letter 2
        const auto row = [](const char* text, const QStringList& letters, const double value)
        {
            QTest::newRow(text) << QString::fromLatin1(text) << letters << value;
        };
        const QString a = QStringLiteral("a");
        const QString b = QStringLiteral("b");
        row("ax + b", {a, b}, 8.0);
        row("a*x^2", {a}, 18.0);
        row("a(x + 1)", {a}, 8.0);
        row("abx", {a, b}, 12.0);
        row("asin(0) + b", {b}, 2.0);
        row("A + a", {QStringLiteral("A"), a}, 4.0);
        row("a%", {a}, 0.02);
        row("sin(0)k", {QStringLiteral("k")}, 0.0);
        row("3", {}, 3.0);
    }

    void letters_areParametersWhenWanted()
    {
        QFETCH(const QString, text);
        QFETCH(const QStringList, letters);
        QFETCH(const double, value);
        const QStringList variables = {QStringLiteral("x")};
        auto expression = Expression::parse(text, variables, US, Expression::Letters::Parameters);
        QVERIFY(expression.has_value());
        QCOMPARE(expression->parameters(), letters);
        for (const QString& letter : letters)
        {
            expression->setParameter(letter, 2.0);
        }
        const double x[] = {3.0};
        const Number exactX[] = {Number(3)};
        QCOMPARE(expression->evaluateFast(AngleUnit::Radians, x), value);
        QCOMPARE(expression->evaluate(AngleUnit::Radians, exactX)->toDouble(), value);
        if (letters.isEmpty() == false)
        {
            QCOMPARE(Expression::parse(text, variables, US).error().kind, Kind::UnknownName);
        }
    }

    void letters_thatLookLikeAName_areAnError()
    {
        const QStringList variables = {QStringLiteral("x")};
        for (const char* text : {"foo", "foo(x)", "lg(x)", "2 sni(x)", "xabc", "In(x)", "X", "speed"})
        {
            const auto expression = Expression::parse(QString::fromLatin1(text), variables, US,
                                                      Expression::Letters::Parameters);
            QVERIFY2(expression.has_value() == false, text);
            QCOMPARE(expression.error().kind, Kind::UnknownName);
        }
    }

    void evaluateFast_outsideTheDomain_isNotANumber()
    {
        const QStringList variables = {QStringLiteral("x")};
        const double minusOne[] = {-1.0};
        for (const char* text : {"ln(x)", "sqrt(x)", "log(x)", "x^0.5", "fact(x)"})
        {
            const auto expression = Expression::parse(QString::fromLatin1(text), variables);
            QVERIFY(expression.has_value());
            QVERIFY2(std::isnan(expression->evaluateFast(AngleUnit::Radians, minusOne)), text);
        }
        const double minusEight[] = {-8.0};
        QCOMPARE(Expression::parse(QStringLiteral("x^(1/3)"), variables)->evaluateFast(AngleUnit::Radians, minusEight),
                 -2.0);
    }
};

QTEST_MAIN(TstExpression)
#include "tst_expression.moc"
