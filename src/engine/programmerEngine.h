#pragma once

// programmerEngine.h
// The keys of the Programmer mode: whole numbers of 8 to 64 bits, in four
// bases, with bitwise operators. Values are kept sign-extended to 64 bits;
// results that do not fit the word size wrap around, as they do in a CPU.

#include "infixEngine.h"

enum class BitOperator { Add, Subtract, Multiply, Divide, Modulo, And, Or, Xor, Nand, Nor, ShiftLeft, ShiftRight };

class ProgrammerEngine : public InfixEngine<qint64, BitOperator>
{
public:
    enum class Base { Hexadecimal = 16, Decimal = 10, Octal = 8, Binary = 2 };
    enum class WordSize { Byte = 8, Word = 16, DoubleWord = 32, QuadWord = 64 };
    // What the << and >> keys do.
    enum class ShiftMode { Arithmetic, Logical, Rotate, RotateThroughCarry };

    [[nodiscard]] Base base() const { return m_base; }
    void setBase(Base base);
    [[nodiscard]] WordSize wordSize() const { return m_wordSize; }
    // Cuts every number of the calculation down to the new size.
    void setWordSize(WordSize size);
    [[nodiscard]] int bits() const { return static_cast<int>(m_wordSize); }
    [[nodiscard]] ShiftMode shiftMode() const { return m_shiftMode; }
    void setShiftMode(const ShiftMode mode) { m_shiftMode = mode; }

    [[nodiscard]] QString displayText() const { return formatted(value(), m_base); }
    // Grouped the way each base is usually read: 1,234 in decimal, FF 00FF in
    // hexadecimal, 0101 1010 in binary.
    [[nodiscard]] QString formatted(qint64 value, Base base) const;

    // 0 to 15; digits the base does not have are ignored.
    void digit(int digit);
    void backspace();
    void toggleSign();
    void bitwiseNot();
    void shiftLeft();
    void shiftRight();

    [[nodiscard]] bool bit(int index) const;
    void toggleBit(int index);

    // Reads digits of the current base, or a 0x, 0o or 0b number.
    bool paste(const QString& text);

protected:
    Result apply(BitOperator op, const qint64& a, const qint64& b) const override;
    [[nodiscard]] int precedence(BitOperator op) const override;
    [[nodiscard]] QString symbol(BitOperator op) const override;
    [[nodiscard]] BitOperator multiplication() const override { return BitOperator::Multiply; }
    [[nodiscard]] QString operandText(const qint64& value) const override { return formatted(value, m_base); }

private:
    // The low bits() of `value`, without and with its sign extended.
    [[nodiscard]] quint64 masked(quint64 value) const;
    [[nodiscard]] qint64 wrapped(quint64 value) const;
    void rotate(bool left);

    Base m_base = Base::Decimal;
    WordSize m_wordSize = WordSize::QuadWord;
    ShiftMode m_shiftMode = ShiftMode::Arithmetic;
    bool m_carry = false; // the extra bit of RotateThroughCarry
};
