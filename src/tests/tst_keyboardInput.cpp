#include <QtTest/QtTest>

#include "keyboardInput.h"

namespace
{
const QLocale US(QLocale::English, QLocale::UnitedStates);
const QLocale GERMANY(QLocale::German, QLocale::Germany);
const QLocale FRANCE(QLocale::French, QLocale::France);

QKeyEvent press(const int key, const QString& text, const Qt::KeyboardModifiers modifiers = Qt::NoModifier,
                const quint32 scanCode = 0)
{
    return QKeyEvent(QEvent::KeyPress, key, modifiers, scanCode, 0, 0, text);
}
} // namespace

class TstKeyboardInput : public QObject
{
    Q_OBJECT

private slots:
    void key_layouts_meanTheSame_data()
    {
        QTest::addColumn<int>("pressed");
        QTest::addColumn<QString>("text");
        QTest::addColumn<int>("scanCode");
        QTest::addColumn<int>("expected");

        QTest::newRow("digit") << int(Qt::Key_7) << "7" << 16 << int(Qt::Key_7);
        QTest::newRow("Persian digit") << 0x06F7 << "۷" << 16 << int(Qt::Key_7);
        QTest::newRow("operator") << int(Qt::Key_Plus) << "+" << 21 << int(Qt::Key_Plus);
        QTest::newRow("times sign") << int(Qt::Key_multiply) << "×" << 0 << int(Qt::Key_Asterisk);
        QTest::newRow("division sign") << int(Qt::Key_division) << "÷" << 0 << int(Qt::Key_Slash);
        QTest::newRow("Arabic percent") << 0x066A << "٪" << 0 << int(Qt::Key_Percent);
        QTest::newRow("Arabic point") << 0x066B << "٫" << 0 << int(Qt::Key_Period);
        QTest::newRow("dead circumflex") << int(Qt::Key_Dead_Circumflex) << "" << 49 << int(Qt::Key_AsciiCircum);
        QTest::newRow("dead tilde") << int(Qt::Key_Dead_Tilde) << "" << 0 << int(Qt::Key_AsciiTilde);
        QTest::newRow("Latin letter") << int(Qt::Key_S) << "s" << 39 << int(Qt::Key_S);
        QTest::newRow("letter moved by the layout") << int(Qt::Key_A) << "a" << 24 << int(Qt::Key_A);
        QTest::newRow("Cyrillic letter") << 0x042B << "ы" << 39 << int(Qt::Key_S);
        QTest::newRow("Greek letter") << 0x03A3 << "σ" << 39 << int(Qt::Key_S);
        QTest::newRow("Cyrillic letter on another key") << 0x0425 << "х" << 34 << 0x0425;
        QTest::newRow("Enter") << int(Qt::Key_Enter) << "\r" << 104 << int(Qt::Key_Enter);
        QTest::newRow("no text") << int(Qt::Key_F9) << "" << 75 << int(Qt::Key_F9);
    }

    void key_layouts_meanTheSame()
    {
        QFETCH(const int, pressed);
        QFETCH(const QString, text);
        QFETCH(const int, scanCode);
        QFETCH(const int, expected);
        const QKeyEvent event = press(pressed, text, Qt::NoModifier, static_cast<quint32>(scanCode));
        QCOMPARE(KeyboardInput::key(event, US), expected);
    }

    void key_separators_followTheLocale()
    {
        const QKeyEvent point = press(Qt::Key_Period, QStringLiteral("."));
        const QKeyEvent comma = press(Qt::Key_Comma, QStringLiteral(","));
        QCOMPARE(KeyboardInput::key(point, US), int(Qt::Key_Period));
        QCOMPARE(KeyboardInput::key(comma, US), int(Qt::Key_unknown));
        QCOMPARE(KeyboardInput::key(point, GERMANY), int(Qt::Key_unknown));
        QCOMPARE(KeyboardInput::key(comma, GERMANY), int(Qt::Key_Period));
        // Thousands have a space in French, so both can only be the point.
        QCOMPARE(KeyboardInput::key(point, FRANCE), int(Qt::Key_Period));
        QCOMPARE(KeyboardInput::key(comma, FRANCE), int(Qt::Key_Period));
    }

    void key_numpadSeparator_isAlwaysThePoint()
    {
        for (const QLocale& locale : {US, GERMANY, FRANCE})
        {
            QCOMPARE(KeyboardInput::key(press(Qt::Key_Period, QStringLiteral("."), Qt::KeypadModifier), locale),
                     int(Qt::Key_Period));
            QCOMPARE(KeyboardInput::key(press(Qt::Key_Comma, QStringLiteral(","), Qt::KeypadModifier), locale),
                     int(Qt::Key_Period));
        }
    }

    void digit_onlyDigits()
    {
        QCOMPARE(KeyboardInput::digit(Qt::Key_0), std::optional<int>(0));
        QCOMPARE(KeyboardInput::digit(Qt::Key_9), std::optional<int>(9));
        QCOMPARE(KeyboardInput::digit(Qt::Key_A), std::optional<int>());
    }

    void numberKey_layoutWithSymbols_isFoundByPlace()
    {
        QCOMPARE(KeyboardInput::numberKey(press(Qt::Key_3, QStringLiteral("3"), Qt::AltModifier, 12)),
                 std::optional<int>(3));
        // The key of 1 on a French keyboard.
        QCOMPARE(KeyboardInput::numberKey(press(Qt::Key_Ampersand, QStringLiteral("&"), Qt::AltModifier, 10)),
                 std::optional<int>(1));
        QCOMPARE(KeyboardInput::numberKey(press(Qt::Key_Agrave, QStringLiteral("à"), Qt::AltModifier, 19)),
                 std::optional<int>(0));
        QCOMPARE(KeyboardInput::numberKey(press(Qt::Key_Q, QStringLiteral("q"), Qt::AltModifier, 24)),
                 std::optional<int>());
    }
};

QTEST_MAIN(TstKeyboardInput)
#include "tst_keyboardInput.moc"
