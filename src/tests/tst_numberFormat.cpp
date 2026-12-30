#include <QtTest/QtTest>

#include "math/numberFormat.h"

namespace
{
Number number(const char* text)
{
    return *Number::fromString(QString::fromLatin1(text));
}

const QLocale US(QLocale::English, QLocale::UnitedStates);
const QLocale GERMANY(QLocale::German, QLocale::Germany);
} // namespace

class TstNumberFormat : public QObject
{
    Q_OBJECT

private slots:
    void format_data()
    {
        QTest::addColumn<QString>("value");
        QTest::addColumn<int>("decimals");
        QTest::addColumn<bool>("scientific");
        QTest::addColumn<QString>("expected");
        const int automatic = NumberFormat::Options::AUTO_DECIMALS;
        QTest::newRow("zero") << "0" << automatic << false << "0";
        QTest::newRow("grouping") << "1234567.891" << automatic << false << "1,234,567.891";
        QTest::newRow("three digits") << "-123" << automatic << false << "-123";
        QTest::newRow("small") << "0.0009765625" << automatic << false << "0.0009765625";
        QTest::newRow("small that fits") << "0.0000001" << automatic << false << "0.0000001";
        QTest::newRow("too small") << "0.00000012345678901234" << automatic << false << "1.2345678901234e-7";
        QTest::newRow("largest plain") << "9999999999999999" << automatic << false << "9,999,999,999,999,999";
        QTest::newRow("too large") << "10000000000000000" << automatic << false << "1e+16";
        QTest::newRow("rounds to 16 digits") << "0.12345678901234567" << automatic << false << "0.1234567890123457";
        QTest::newRow("scientific") << "1500" << automatic << true << "1.5e+3";
        QTest::newRow("scientific zero") << "0" << automatic << true << "0e+0";
        QTest::newRow("fixed pads") << "2.5" << 2 << false << "2.50";
        QTest::newRow("fixed rounds") << "1.005" << 2 << false << "1.01";
        QTest::newRow("fixed whole") << "1234.5" << 0 << false << "1,235";
        QTest::newRow("fixed tiny") << "0.000000001" << 2 << false << "0.00";
    }

    void format()
    {
        QFETCH(const QString, value);
        QFETCH(const int, decimals);
        QFETCH(const bool, scientific);
        QFETCH(const QString, expected);
        NumberFormat::Options options;
        options.decimals = decimals;
        options.scientific = scientific;
        QCOMPARE(NumberFormat::format(*Number::fromString(value), options, US), expected);
    }

    void format_otherLocale_usesItsSeparators()
    {
        QCOMPARE(NumberFormat::format(number("1234.5"), NumberFormat::Options(), GERMANY), QStringLiteral("1.234,5"));
    }

    void formatTyped_keepsWhatWasTyped()
    {
        QCOMPARE(NumberFormat::formatTyped(QStringLiteral("1234."), US), QStringLiteral("1,234."));
        QCOMPARE(NumberFormat::formatTyped(QStringLiteral("-0.500"), US), QStringLiteral("-0.500"));
        QCOMPARE(NumberFormat::formatTyped(QStringLiteral("1234.50"), GERMANY), QStringLiteral("1.234,50"));
        QCOMPARE(NumberFormat::formatTyped(QStringLiteral("1.5e-3"), US), QStringLiteral("1.5e-3"));
    }

    void toNeutral_readsBothLocales()
    {
        QCOMPARE(NumberFormat::toNeutral(QStringLiteral(" 1,234.5 "), US), QStringLiteral("1234.5"));
        QCOMPARE(NumberFormat::toNeutral(QStringLiteral("1.234,5"), GERMANY), QStringLiteral("1234.5"));
        QCOMPARE(NumberFormat::toNeutral(QStringLiteral("\u22125"), US), QStringLiteral("-5"));
    }

    void format_localeWithOwnDigits_usesThem()
    {
        const QLocale persian(QLocale::Persian, QLocale::Iran);
        const Number number = *Number::fromString(QStringLiteral("1234.5"));
        const QString text = NumberFormat::format(number, NumberFormat::Options(), persian);
        QCOMPARE(text, QStringLiteral("۱٬۲۳۴٫۵"));
        QCOMPARE(NumberFormat::formatTyped(QStringLiteral("-60."), persian), QStringLiteral("-۶۰٫"));
        QCOMPARE(NumberFormat::toNeutral(text, persian), QStringLiteral("1234.5"));
        // The digits on the keyboard work as well.
        QCOMPARE(NumberFormat::toNeutral(QStringLiteral("12٫5"), persian), QStringLiteral("12.5"));
    }
};

QTEST_MAIN(TstNumberFormat)
#include "tst_numberFormat.moc"
