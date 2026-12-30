#pragma once

// infixEngine.h
// What pressing a calculator's keys does, as far as every mode shares it:
// operators waiting for their second operand, parentheses, replacing an
// operator pressed by mistake, repeating "=", the expression above the
// result, and undo. CalculatorEngine and ProgrammerEngine add their own
// numbers, operators and keys.
//
// The whole state is one plain value, so undo just keeps earlier copies.

#include <QList>
#include <QString>

#include <expected>
#include <memory>
#include <optional>
#include <utility>

#include "../math/number.h"
#include "numberEntry.h"

template <typename Value, typename Operator>
class InfixEngine
{
public:
    using Result = std::expected<Value, MathError>;

    // A finished calculation, for the history: "5 + 3 =" and 8.
    struct Evaluation
    {
        QString expression;
        Value result;
    };

    virtual ~InfixEngine() = default;

    [[nodiscard]] const Value& value() const { return m_state.value; }
    [[nodiscard]] std::optional<MathError> error() const { return m_state.error; }
    [[nodiscard]] bool isEntering() const { return m_state.entering; }
    // Whether "=" was the last thing pressed, so a digit starts over.
    [[nodiscard]] bool isFinished() const { return m_state.finished; }
    [[nodiscard]] int openParentheses() const { return static_cast<int>(m_state.frames.size()) - 1; }
    // Whether there is nothing for C to clear beyond the number shown: CE and
    // C then do the same.
    [[nodiscard]] bool isExpressionEmpty() const
    {
        return m_state.frames.size() == 1 && m_state.frames.constFirst().tokens.isEmpty() == true
            && m_state.operandTokens.isEmpty() == true && m_state.finished == false;
    }

    // The line above the result: "5 + 3 =", or "2 × (" while one is open.
    [[nodiscard]] QString expressionText() const
    {
        if (m_state.finished == true || m_state.error.has_value() == true)
        {
            return joined(m_state.finishedTokens);
        }
        Tokens tokens;
        for (qsizetype i = 0; i < m_state.frames.size(); ++i)
        {
            if (i > 0)
            {
                tokens.append(Token(QStringLiteral("(")));
            }
            tokens.append(m_state.frames.at(i).tokens);
        }
        tokens.append(m_state.operandTokens);
        return joined(tokens);
    }

    void pressOperator(const Operator op)
    {
        if (m_state.error.has_value() == true) return;
        saveForUndo();
        addOperator(op);
    }

    void openParenthesis()
    {
        if (m_state.error.has_value() == true || openParentheses() >= MAX_OPEN_PARENTHESES) return;
        saveForUndo();
        if (m_state.finished == true)
        {
            m_state = State();
        }
        const bool hasOperand = m_state.entering == true || m_state.operandTokens.isEmpty() == false;
        if (hasOperand == true)
        {
            addOperator(multiplication()); // 5(3 is 5 × (3
        }
        m_state.frames.append(Frame());
        m_state.value = Value();
        m_state.entering = false;
        m_state.operandReady = false;
        m_state.beforeOperator.reset();
    }

    void closeParenthesis()
    {
        if (m_state.error.has_value() == true || openParentheses() == 0) return;
        saveForUndo();
        closeGroup();
    }

    // Finishes the calculation, or repeats its last operation when it already
    // is. Nothing when it ended in an error.
    std::optional<Evaluation> equals()
    {
        saveForUndo();
        if (m_state.error.has_value() == true)
        {
            m_state = State();
            return std::nullopt;
        }

        Tokens tokens;
        Result result = m_state.value;
        if (m_state.finished == true)
        {
            tokens.append(Token(m_state.value));
            if (m_state.repeatOperator.has_value() == true)
            {
                tokens.append(Token(symbol(*m_state.repeatOperator)));
                tokens.append(Token(m_state.repeatOperand));
                result = apply(*m_state.repeatOperator, m_state.value, m_state.repeatOperand);
            }
        }
        else
        {
            while (openParentheses() > 0 && m_state.error.has_value() == false)
            {
                closeGroup();
            }
            if (m_state.error.has_value() == true) return std::nullopt;
            Frame& frame = m_state.frames.last();
            m_state.repeatOperator.reset();
            if (frame.operators.isEmpty() == false)
            {
                m_state.repeatOperator = frame.operators.constLast();
                m_state.repeatOperand = m_state.value;
            }
            frame.tokens.append(operandTokens());
            frame.values.append(m_state.value);
            tokens = frame.tokens;
            result = reduce(frame, 0);
        }

        tokens.append(Token(QStringLiteral("=")));
        finish(tokens, result);
        if (result.has_value() == false) return std::nullopt;
        return Evaluation{joined(tokens), *result};
    }

    void clear()
    {
        saveForUndo();
        m_state = State();
    }

    // Only the number shown, not the calculation it belongs to.
    void clearEntry()
    {
        saveForUndo();
        if (m_state.finished == true || m_state.error.has_value() == true)
        {
            m_state = State();
            return;
        }
        setOperand(Value(), {});
    }

    // Uses a number from elsewhere as the operand: memory, history, a paste.
    void insertValue(const Value& value)
    {
        saveForUndo();
        beginOperand();
        setOperand(value, {});
    }

    // Shows a calculation from the history as if it had just been finished.
    void restore(const QString& expression, const Value& result)
    {
        saveForUndo();
        m_state = State();
        m_state.finished = true;
        m_state.finishedTokens = {Token(expression)};
        m_state.value = result;
    }

    [[nodiscard]] bool canUndo() const { return m_undo.isEmpty() == false; }
    [[nodiscard]] bool canRedo() const { return m_redo.isEmpty() == false; }

    void undo()
    {
        if (canUndo() == false) return;
        m_redo.append(m_state);
        m_state = m_undo.takeLast();
    }

    void redo()
    {
        if (canRedo() == false) return;
        m_undo.append(m_state);
        m_state = m_redo.takeLast();
    }

protected:
    // A piece of the expression: fixed text, or a number that is written out
    // when it is shown, in the base and format chosen by then.
    struct Token
    {
        explicit Token(QString tokenText) : text(std::move(tokenText)) {}
        explicit Token(const Value& tokenValue) : value(tokenValue) {}

        QString text;
        std::optional<Value> value;
    };
    using Tokens = QList<Token>;

    // What is inside one pair of parentheses, or outside of all of them.
    struct Frame
    {
        QList<Value> values;
        QList<Operator> operators;
        Tokens tokens;
    };

    struct State
    {
        QList<Frame> frames = {Frame()};
        Value value = Value(); // what the display shows
        NumberEntry entry;     // while `entering`, for engines that type into it
        bool entering = false;
        // Whether the value shown was put there for the operator before it,
        // rather than being its first operand still.
        bool operandReady = true;
        // How the operand came about, "sqr(5)"; empty for a plain number.
        Tokens operandTokens;
        bool operandIsGroup = false; // it is "( ... )"
        bool finished = false;
        Tokens finishedTokens;
        std::optional<Operator> repeatOperator;
        Value repeatOperand = Value();
        std::optional<MathError> error;
        // The state before the last operator, to replace that operator.
        std::shared_ptr<const State> beforeOperator;
    };

    virtual Result apply(Operator op, const Value& a, const Value& b) const = 0;
    // Higher binds stronger; at least 0.
    [[nodiscard]] virtual int precedence(Operator op) const = 0;
    [[nodiscard]] virtual QString symbol(Operator op) const = 0;
    [[nodiscard]] virtual Operator multiplication() const = 0;
    // A number as the expression shows it.
    [[nodiscard]] virtual QString operandText(const Value& value) const = 0;

    void saveForUndo()
    {
        m_undo.append(m_state);
        if (m_undo.size() > MAX_UNDO_STEPS)
        {
            m_undo.removeFirst();
        }
        m_redo.clear();
    }

    // Makes room for a new operand: after a finished calculation or an error
    // it starts over, and right after "( ... )" it multiplies.
    void beginOperand()
    {
        if (m_state.finished == true || m_state.error.has_value() == true)
        {
            m_state = State();
        }
        else if (m_state.operandIsGroup == true)
        {
            addOperator(multiplication());
        }
    }

    void setOperand(const Value& value, const Tokens& tokens)
    {
        m_state.value = value;
        m_state.operandTokens = tokens;
        m_state.operandIsGroup = false;
        m_state.entering = false;
        m_state.operandReady = true;
    }

    // Replaces the operand with a function of it, written `name`( operand ).
    void applyFunction(const QString& name, const Result& result)
    {
        Tokens tokens = {Token(name + QLatin1Char('('))};
        if (m_state.finished == true)
        {
            tokens.append(Token(m_state.value));
            m_state = State();
        }
        else if (m_state.operandIsGroup == true)
        {
            tokens.append(m_state.operandTokens.sliced(1, m_state.operandTokens.size() - 2));
        }
        else
        {
            tokens.append(operandTokens());
        }
        tokens.append(Token(QStringLiteral(")")));

        if (result.has_value() == false)
        {
            Tokens all = m_state.frames.constLast().tokens;
            all.append(tokens);
            finish(all, result);
            return;
        }
        setOperand(*result, tokens);
    }

    State m_state;

private:
    static constexpr int MAX_OPEN_PARENTHESES = 25;
    static constexpr int MAX_UNDO_STEPS = 200;

    [[nodiscard]] QString joined(const Tokens& tokens) const
    {
        QString text;
        for (const Token& token : tokens)
        {
            const QString part = token.value.has_value() == true ? operandText(*token.value) : token.text;
            const bool attached = text.isEmpty() == true || text.endsWith(QLatin1Char('(')) == true
                || part == QLatin1String(")");
            text += attached == true ? part : QLatin1Char(' ') + part;
        }
        return text;
    }

    [[nodiscard]] Tokens operandTokens() const
    {
        return m_state.operandTokens.isEmpty() == true ? Tokens{Token(m_state.value)} : m_state.operandTokens;
    }

    // Applies the waiting operators that bind at least as strong as
    // `minimum`, last to first. The frame must hold one more value than it
    // has operators.
    Result reduce(Frame& frame, const int minimum) const
    {
        while (frame.operators.isEmpty() == false && precedence(frame.operators.constLast()) >= minimum)
        {
            const Value right = frame.values.takeLast();
            const Value left = frame.values.takeLast();
            const Result result = apply(frame.operators.takeLast(), left, right);
            if (result.has_value() == false)
            {
                return result;
            }
            frame.values.append(*result);
        }
        return frame.values.constLast();
    }

    void addOperator(const Operator op)
    {
        if (m_state.finished == true)
        {
            const Value value = m_state.value;
            m_state = State();
            m_state.value = value;
        }
        if (m_state.operandReady == false && m_state.beforeOperator != nullptr)
        {
            const std::shared_ptr<const State> earlier = m_state.beforeOperator;
            m_state = *earlier;
        }
        std::shared_ptr<State> before = std::make_shared<State>(m_state);
        before->beforeOperator.reset();

        Frame& frame = m_state.frames.last();
        frame.tokens.append(operandTokens());
        frame.values.append(m_state.value);
        const Result result = reduce(frame, precedence(op));
        if (result.has_value() == false)
        {
            finish(frame.tokens, result);
            return;
        }
        frame.operators.append(op);
        frame.tokens.append(Token(symbol(op)));
        m_state.value = *result;
        m_state.operandTokens.clear();
        m_state.operandIsGroup = false;
        m_state.entering = false;
        m_state.operandReady = false;
        m_state.beforeOperator = std::move(before);
    }

    void closeGroup()
    {
        Frame frame = m_state.frames.takeLast();
        frame.tokens.append(operandTokens());
        frame.values.append(m_state.value);
        const Result result = reduce(frame, 0);

        Tokens tokens = {Token(QStringLiteral("("))};
        tokens.append(frame.tokens);
        tokens.append(Token(QStringLiteral(")")));
        if (result.has_value() == false)
        {
            finish(tokens, result);
            return;
        }
        setOperand(*result, tokens);
        m_state.operandIsGroup = true;
        m_state.beforeOperator.reset();
    }

    // Ends the calculation with its result, or the error it ran into.
    void finish(Tokens tokens, const Result& result)
    {
        const std::optional<Operator> repeatOperator = m_state.repeatOperator;
        const Value repeatOperand = m_state.repeatOperand;
        m_state = State();
        m_state.finishedTokens = std::move(tokens);
        if (result.has_value() == false)
        {
            m_state.error = result.error();
            return;
        }
        m_state.finished = true;
        m_state.value = *result;
        m_state.repeatOperator = repeatOperator;
        m_state.repeatOperand = repeatOperand;
    }

    QList<State> m_undo;
    QList<State> m_redo;
};
