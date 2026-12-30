#include <QtTest/QtTest>

#include "engine/programmerEngine.h"

namespace
{
using Base = ProgrammerEngine::Base;
using WordSize = ProgrammerEngine::WordSize;
using ShiftMode = ProgrammerEngine::ShiftMode;

void type(ProgrammerEngine& engine, const char* digits)
{
    for (const char* digit = digits; *digit != '\0'; ++digit)
    {
        engine.digit(QString(QLatin1Char(*digit)).toInt(nullptr, 16));
    }
}

qint64 calculate(ProgrammerEngine& engine, const char* a, const BitOperator op, const char* b)
{
    engine.clear();
    type(engine, a);
    engine.pressOperator(op);
    type(engine, b);
    engine.equals();
    return engine.value();
}
} // namespace

class TstProgrammerEngine : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedStates));
    }

    void operators_onHexadecimalNumbers()
    {
        ProgrammerEngine engine;
        engine.setBase(Base::Hexadecimal);
        QCOMPARE(calculate(engine, "F0", BitOperator::And, "3C"), 0x30);
        QCOMPARE(calculate(engine, "F0", BitOperator::Or, "F"), 0xFF);
        QCOMPARE(calculate(engine, "FF", BitOperator::Xor, "F"), 0xF0);
        QCOMPARE(calculate(engine, "F", BitOperator::Nand, "F"), ~qint64(0xF));
        QCOMPARE(calculate(engine, "F", BitOperator::Nor, "0"), ~qint64(0xF));
        QCOMPARE(calculate(engine, "1", BitOperator::ShiftLeft, "8"), 0x100);
        QCOMPARE(calculate(engine, "11", BitOperator::Modulo, "A"), 7);
    }

    void precedence_followsTheOrderOfOperations()
    {
        ProgrammerEngine engine;
        type(engine, "1");
        engine.pressOperator(BitOperator::Or);
        type(engine, "6");
        engine.pressOperator(BitOperator::And);
        type(engine, "3");
        engine.pressOperator(BitOperator::Add);
        type(engine, "1");
        engine.equals();
        QCOMPARE(engine.value(), 1 | (6 & (3 + 1)));
    }

    void division_edgeCases()
    {
        ProgrammerEngine engine;
        QCOMPARE(calculate(engine, "17", BitOperator::Divide, "5"), 3);
        calculate(engine, "5", BitOperator::Divide, "0");
        QCOMPARE(engine.error(), MathError::DivideByZero);

        engine.clear();
        engine.setWordSize(WordSize::QuadWord);
        QVERIFY(engine.paste(QStringLiteral("-9223372036854775808")));
        engine.pressOperator(BitOperator::Divide);
        QVERIFY(engine.paste(QStringLiteral("-1")));
        engine.equals();
        QCOMPARE(engine.value(), std::numeric_limits<qint64>::min());
    }

    void results_wrapToTheWordSize()
    {
        ProgrammerEngine engine;
        engine.setWordSize(WordSize::Byte);
        QCOMPARE(calculate(engine, "127", BitOperator::Add, "1"), -128);
        QCOMPARE(calculate(engine, "100", BitOperator::Multiply, "3"), 44);
    }

    void digit_thatNoLongerFits_isIgnored()
    {
        ProgrammerEngine engine;
        engine.setWordSize(WordSize::Byte);
        type(engine, "1281"); // the 8 would make 128
        QCOMPARE(engine.value(), 121);
        engine.clear();
        engine.setBase(Base::Hexadecimal);
        type(engine, "FF1");
        QCOMPARE(engine.value(), -1);
        QCOMPARE(engine.displayText(), QStringLiteral("FF"));
        engine.clear();
        engine.setWordSize(WordSize::QuadWord);
        type(engine, "FFFFFFFFFFFFFFFF1");
        QCOMPARE(engine.value(), -1);
    }

    void digit_outsideTheBase_isIgnored()
    {
        ProgrammerEngine engine;
        engine.setBase(Base::Binary);
        type(engine, "1021");
        QCOMPARE(engine.value(), 5);
    }

    void setWordSize_cutsTheValue()
    {
        ProgrammerEngine engine;
        type(engine, "511");
        engine.setWordSize(WordSize::Byte);
        QCOMPARE(engine.value(), -1);
        engine.setWordSize(WordSize::QuadWord);
        QCOMPARE(engine.value(), -1);
    }

    void formatted_inEveryBase()
    {
        ProgrammerEngine engine;
        QCOMPARE(engine.formatted(1234567, Base::Decimal), QStringLiteral("1,234,567"));
        QCOMPARE(engine.formatted(-1234, Base::Decimal), QStringLiteral("-1,234"));
        QCOMPARE(engine.formatted(0xFF00FF, Base::Hexadecimal), QStringLiteral("FF 00FF"));
        QCOMPARE(engine.formatted(0755, Base::Octal), QStringLiteral("755"));
        QCOMPARE(engine.formatted(5, Base::Binary), QStringLiteral("0101"));
        QCOMPARE(engine.formatted(0, Base::Binary), QStringLiteral("0"));
        engine.setWordSize(WordSize::Word);
        QCOMPARE(engine.formatted(-1, Base::Hexadecimal), QStringLiteral("FFFF"));
    }

    void expression_followsTheBase()
    {
        ProgrammerEngine engine;
        type(engine, "255");
        engine.pressOperator(BitOperator::And);
        QCOMPARE(engine.expressionText(), QStringLiteral("255 AND"));
        engine.setBase(Base::Hexadecimal);
        QCOMPARE(engine.expressionText(), QStringLiteral("FF AND"));
    }

    void shiftRight_arithmeticAndLogical()
    {
        ProgrammerEngine engine;
        engine.setWordSize(WordSize::Byte);
        engine.setBase(Base::Hexadecimal);
        QCOMPARE(calculate(engine, "80", BitOperator::ShiftRight, "4"), -8);
        calculate(engine, "80", BitOperator::ShiftRight, "FF"); // by -1
        QCOMPARE(engine.error(), MathError::Undefined);
        engine.setShiftMode(ShiftMode::Logical);
        QCOMPARE(calculate(engine, "80", BitOperator::ShiftRight, "4"), 8);
        QCOMPARE(calculate(engine, "80", BitOperator::ShiftRight, "9"), 0);
    }

    void rotate_withAndWithoutCarry()
    {
        ProgrammerEngine engine;
        engine.setWordSize(WordSize::Byte);
        engine.setBase(Base::Hexadecimal);
        engine.setShiftMode(ShiftMode::Rotate);
        type(engine, "81");
        engine.shiftLeft();
        QCOMPARE(engine.displayText(), QStringLiteral("3"));
        engine.shiftRight();
        QCOMPARE(engine.displayText(), QStringLiteral("81"));
        engine.setShiftMode(ShiftMode::RotateThroughCarry);
        engine.shiftLeft();
        QCOMPARE(engine.displayText(), QStringLiteral("2"));
        engine.shiftLeft();
        QCOMPARE(engine.displayText(), QStringLiteral("5"));
    }

    void bits_canBeToggled()
    {
        ProgrammerEngine engine;
        engine.toggleBit(3);
        QCOMPARE(engine.value(), 8);
        QVERIFY(engine.bit(3));
        engine.toggleBit(63);
        QVERIFY(engine.value() < 0);
        engine.toggleBit(63);
        engine.toggleBit(3);
        QCOMPARE(engine.value(), 0);
    }

    void bitwiseNotAndNegate()
    {
        ProgrammerEngine engine;
        type(engine, "5");
        engine.bitwiseNot();
        QCOMPARE(engine.value(), -6);
        QCOMPARE(engine.expressionText(), QStringLiteral("NOT(5)"));
        engine.toggleSign();
        QCOMPARE(engine.value(), 6);
    }

    void paste_readsPrefixes()
    {
        ProgrammerEngine engine;
        QVERIFY(engine.paste(QStringLiteral("0xFF")));
        QCOMPARE(engine.value(), 255);
        QVERIFY(engine.paste(QStringLiteral("0b1010")));
        QCOMPARE(engine.value(), 10);
        QVERIFY(engine.paste(QStringLiteral("1,000")));
        QCOMPARE(engine.value(), 1000);
        QVERIFY(engine.paste(QStringLiteral("12.5")) == false);
        engine.setBase(Base::Hexadecimal);
        QVERIFY(engine.paste(QStringLiteral("0b1")));
        QCOMPARE(engine.value(), 0xB1);
    }
};

QTEST_MAIN(TstProgrammerEngine)
#include "tst_programmerEngine.moc"
