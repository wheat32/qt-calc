#include <QtTest/QtTest>

#include "engine/calculatorEngine.h"

namespace
{
using Order = CalculatorEngine::Order;

// Presses keys written as a string: digits . + - * / = and
//   ( )  parentheses     ^  power           %  percent    n  +/-
//   q    square          r  square root     <  backspace  C  clear
//   E    clear entry     e  exponent        u  undo       U  redo
//   !    factorial       s  sine
void press(CalculatorEngine& engine, const char* keys)
{
    for (const char* key = keys; *key != '\0'; ++key)
    {
        switch (*key)
        {
            case '.':
                engine.decimalPoint();
                break;

            case '+':
                engine.pressOperator(CalcOperator::Add);
                break;

            case '-':
                engine.pressOperator(CalcOperator::Subtract);
                break;

            case '*':
                engine.pressOperator(CalcOperator::Multiply);
                break;

            case '/':
                engine.pressOperator(CalcOperator::Divide);
                break;

            case '^':
                engine.pressOperator(CalcOperator::Power);
                break;

            case '=':
                engine.equals();
                break;

            case '(':
                engine.openParenthesis();
                break;

            case ')':
                engine.closeParenthesis();
                break;

            case '%':
                engine.percent();
                break;

            case 'n':
                engine.toggleSign();
                break;

            case 'q':
                engine.apply(CalcFunction::Square);
                break;

            case 'r':
                engine.apply(CalcFunction::SquareRoot);
                break;

            case '!':
                engine.apply(CalcFunction::Factorial);
                break;

            case 's':
                engine.apply(CalcFunction::Sine);
                break;

            case '<':
                engine.backspace();
                break;

            case 'C':
                engine.clear();
                break;

            case 'E':
                engine.clearEntry();
                break;

            case 'e':
                engine.exponent();
                break;

            case 'u':
                engine.undo();
                break;

            case 'U':
                engine.redo();
                break;

            default:
                engine.digit(*key - '0');
                break;
        }
    }
}
} // namespace

class TstCalculatorEngine : public QObject
{
    Q_OBJECT

private slots:
    void keys_data()
    {
        QTest::addColumn<bool>("scientific");
        QTest::addColumn<QByteArray>("keys");
        QTest::addColumn<QString>("display");
        QTest::addColumn<QString>("expression");
        const auto row = [](const char* name, const bool scientific, const char* keys, const char* display,
                            const char* expression)
        {
            QTest::newRow(name) << scientific << QByteArray(keys) << QString::fromUtf8(display)
                                << QString::fromUtf8(expression);
        };
        row("start", false, "", "0", "");
        row("typing", false, "1234.50", "1,234.50", "");
        row("leading zeros", false, "007", "7", "");
        row("second point ignored", false, "1.2.3", "1.23", "");
        row("sixteen digits", false, "12345678901234567", "1,234,567,890,123,456", "");
        row("addition", false, "5+3=", "8", "5 + 3 =");
        row("left to right", false, "2+3*4=", "20", "2 + 3 × 4 =");
        row("running result", false, "2+3*", "5", "2 + 3 ×");
        row("precedence", true, "2+3*4=", "14", "2 + 3 × 4 =");
        row("precedence before equals", true, "2*3+", "6", "2 × 3 +");
        row("precedence waits", true, "2+3*", "3", "2 + 3 ×");
        row("operator replaced", false, "5+*3=", "15", "5 × 3 =");
        row("operator replaced after a product", true, "2+3+*4=", "14", "2 + 3 × 4 =");
        row("repeated equals", false, "8+3===", "17", "14 + 3 =");
        row("equals after operator", false, "5+=", "10", "5 + 5 =");
        row("equals alone", false, "5=", "5", "5 =");
        row("digit after equals starts over", false, "5+3=2", "2", "");
        row("operator after equals continues", false, "5+3=*2=", "16", "8 × 2 =");
        row("negate typed", false, "5n", "-5", "");
        row("negate back", false, "5nn3", "53", "");
        row("negate result", false, "5+3=n", "-8", "negate(8)");
        row("negate zero", false, "n", "0", "");
        row("square", false, "5q", "25", "sqr(5)");
        row("nested functions", false, "3qq", "81", "sqr(sqr(3))");
        row("function in expression", false, "1+9r=", "4", "1 + √(9) =");
        row("function replaced by digits", false, "9r2", "2", "");
        row("percent of sum", false, "200+10%=", "220", "200 + 20 =");
        row("percent of product", false, "200*10%=", "20", "200 × 0.1 =");
        row("percent alone", false, "50%", "0.5", "0.5");
        row("backspace", false, "123<<", "1", "");
        row("backspace to zero", false, "1<", "0", "");
        row("backspace leaves results", false, "5+3=<", "8", "5 + 3 =");
        row("clear entry", false, "5+3E4=", "9", "5 + 4 =");
        row("clear", false, "5+3C", "0", "");
        row("clear entry after equals", false, "5+3=E", "0", "");
        row("exact thirds", false, "1/3*3-1=", "0", "1 ÷ 3 × 3 - 1 =");
        row("parentheses", true, "2*(3+4)=", "14", "2 × (3 + 4) =");
        row("open parenthesis shown", true, "2*(3+", "3", "2 × (3 +");
        row("nested parentheses", true, "((1+2)*3)+1=", "10", "((1 + 2) × 3) + 1 =");
        row("equals closes parentheses", true, "2*(3+4=", "14", "2 × (3 + 4) =");
        row("function of a group", true, "(1+2)q", "9", "sqr(1 + 2)");
        row("implicit multiplication before", true, "5(2+1)=", "15", "5 × (2 + 1) =");
        row("implicit multiplication after", true, "(2+1)5=", "15", "(2 + 1) × 5 =");
        row("closing without opening", true, "5)", "5", "");
        row("power is left associative", true, "2^3^2=", "64", "2 ^ 3 ^ 2 =");
        row("exponent", true, "15e3", "15.e+3", "");
        row("negative exponent", true, "1.5e3n=", "0.0015", "0.0015 =");
        row("factorial", true, "5!", "120", "fact(5)");
        row("sine", true, "30s", "0.5", "sin₀(30)");
        row("undo digit", false, "123u", "12", "");
        row("undo equals", false, "5+3=u", "3", "5 +");
        row("undo clear", false, "5+3Cu", "3", "5 +");
        row("undo and redo", false, "5+3=uuUU", "8", "5 + 3 =");
        row("typing drops redo", false, "12u3U", "13", "");
    }

    void keys()
    {
        QFETCH(const bool, scientific);
        QFETCH(const QByteArray, keys);
        QFETCH(const QString, display);
        QFETCH(const QString, expression);
        CalculatorEngine engine(scientific == true ? Order::Precedence : Order::LeftToRight,
                                QLocale(QLocale::English, QLocale::UnitedStates));
        press(engine, keys.constData());
        QVERIFY(engine.error().has_value() == false);
        QCOMPARE(engine.displayText(), display);
        QCOMPARE(engine.expressionText(), expression);
    }

    void errors_blockEverythingUntilADigit()
    {
        CalculatorEngine engine(Order::LeftToRight, QLocale::c());
        press(engine, "5/0=");
        QCOMPARE(engine.error(), MathError::DivideByZero);
        QCOMPARE(engine.expressionText(), QStringLiteral("5 \u00F7 0 ="));
        press(engine, "+qn%");
        QCOMPARE(engine.error(), MathError::DivideByZero);
        press(engine, "7");
        QVERIFY(engine.error().has_value() == false);
        QCOMPARE(engine.displayText(), QStringLiteral("7"));
    }

    void errors_ofFunctions()
    {
        CalculatorEngine engine(Order::LeftToRight, QLocale::c());
        press(engine, "4nr");
        QCOMPARE(engine.error(), MathError::InvalidInput);
        QCOMPARE(engine.expressionText(), QStringLiteral("\u221A(-4)"));
        press(engine, "u");
        QVERIFY(engine.error().has_value() == false);
        QCOMPARE(engine.displayText(), QStringLiteral("-4"));
    }

    void equals_returnsWhatTheHistoryKeeps()
    {
        CalculatorEngine engine(Order::LeftToRight, QLocale(QLocale::English, QLocale::UnitedStates));
        press(engine, "1200+34");
        const auto evaluation = engine.equals();
        QVERIFY(evaluation.has_value());
        QCOMPARE(evaluation->expression, QStringLiteral("1,200 + 34 ="));
        QVERIFY(evaluation->result == Number(1234));
    }

    void restore_showsTheCalculationAsFinished()
    {
        CalculatorEngine engine(Order::LeftToRight, QLocale::c());
        engine.restore(QStringLiteral("5 + 3 ="), Number(8));
        QCOMPARE(engine.expressionText(), QStringLiteral("5 + 3 ="));
        press(engine, "+1=");
        QCOMPARE(engine.displayText(), QStringLiteral("9"));
    }

    void decimals_roundWhatIsShownOnly()
    {
        CalculatorEngine engine(Order::LeftToRight, QLocale::c());
        engine.setDecimals(2);
        press(engine, "2/3=");
        QCOMPARE(engine.displayText(), QStringLiteral("0.67"));
        press(engine, "*3=");
        QCOMPARE(engine.displayText(), QStringLiteral("2.00"));
        press(engine, "1.2345");
        QCOMPARE(engine.displayText(), QStringLiteral("1.2345"));
    }

    void insertConstant_isShownByName()
    {
        CalculatorEngine engine(Order::Precedence, QLocale::c());
        press(engine, "2*");
        engine.insertConstant(Number::pi(), QStringLiteral("\u03C0"));
        press(engine, "=");
        QCOMPARE(engine.expressionText(), QStringLiteral("2 \u00D7 \u03C0 ="));
        QCOMPARE(engine.displayText().first(6), QStringLiteral("6.2831"));
    }

    void paste_readsNumbersOnly()
    {
        CalculatorEngine engine(Order::LeftToRight, QLocale(QLocale::English, QLocale::UnitedStates));
        QVERIFY(engine.paste(QStringLiteral("1,234.5\n")));
        QCOMPARE(engine.displayText(), QStringLiteral("1,234.5"));
        QVERIFY(engine.paste(QStringLiteral("hello")) == false);
        QCOMPARE(engine.displayText(), QStringLiteral("1,234.5"));
    }
};

QTEST_MAIN(TstCalculatorEngine)
#include "tst_calculatorEngine.moc"
