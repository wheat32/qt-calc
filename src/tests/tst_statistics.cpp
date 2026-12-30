#include <QtTest/QtTest>

#include "math/numberFormat.h"
#include "math/statistics.h"

namespace
{
QList<Number> numbers(const QStringList& values)
{
    QList<Number> result;
    for (const QString& value : values)
    {
        result.append(*Number::fromString(value));
    }
    return result;
}

QString text(const std::optional<Number>& value)
{
    return value.has_value() == true ? NumberFormat::format(*value, NumberFormat::Options(), QLocale::c())
                                     : QStringLiteral("none");
}
} // namespace

class TstStatistics : public QObject
{
    Q_OBJECT

private slots:
    void summarize_severalNumbers()
    {
        const auto summary = Statistics::summarize(numbers({"2", "4", "4", "4", "5", "5", "7", "9"}));
        QVERIFY(summary.has_value());
        QCOMPARE(summary->count, 8);
        QCOMPARE(text(summary->sum), QStringLiteral("40"));
        QCOMPARE(text(summary->sumOfSquares), QStringLiteral("232"));
        QCOMPARE(text(summary->mean), QStringLiteral("5"));
        QCOMPARE(text(summary->median), QStringLiteral("4.5"));
        QCOMPARE(text(summary->minimum), QStringLiteral("2"));
        QCOMPARE(text(summary->maximum), QStringLiteral("9"));
        QCOMPARE(text(summary->populationDeviation), QStringLiteral("2"));
        QCOMPARE(text(summary->sampleDeviation), QStringLiteral("2.138089935299395"));
    }

    void summarize_unsortedOddCount_findsTheMedian()
    {
        QCOMPARE(text(Statistics::summarize(numbers({"9", "-1", "3"}))->median), QStringLiteral("3"));
    }

    void summarize_equalFractions_haveNoDeviation()
    {
        QCOMPARE(text(Statistics::summarize(numbers({"0.1", "0.1", "0.1"}))->populationDeviation), QStringLiteral("0"));
    }

    void summarize_oneAndNoNumbers()
    {
        const auto one = Statistics::summarize(numbers({"3"}));
        QCOMPARE(text(one->populationDeviation), QStringLiteral("0"));
        QCOMPARE(text(one->sampleDeviation), QStringLiteral("none"));
        const auto none = Statistics::summarize({});
        QCOMPARE(none->count, 0);
        QCOMPARE(text(none->mean), QStringLiteral("none"));
    }

    void summarize_tooLarge_isAnOverflow()
    {
        QCOMPARE(Statistics::summarize(numbers({"1e9000"})).error(), MathError::Overflow);
    }

    void parseList_separators_data()
    {
        QTest::addColumn<QString>("input");
        QTest::addColumn<QString>("locale");
        QTest::addColumn<QStringList>("expected");
        QTest::newRow("spaces") << "1 2.5  -3" << "C" << QStringList{"1", "2.5", "-3"};
        QTest::newRow("commas") << "1,2, 3," << "C" << QStringList{"1", "2", "3"};
        QTest::newRow("a column") << "1\n2\n3\n" << "C" << QStringList{"1", "2", "3"};
        QTest::newRow("a decimal comma") << "1,5; 2,5 3" << "de_DE" << QStringList{"1.5", "2.5", "3"};
        QTest::newRow("nothing") << "  " << "C" << QStringList();
    }

    void parseList_separators()
    {
        QFETCH(QString, input);
        QFETCH(QString, locale);
        QFETCH(QStringList, expected);
        const auto parsed = Statistics::parseList(input, QLocale(locale));
        QVERIFY(parsed.has_value());
        QStringList texts;
        for (const Number& number : *parsed)
        {
            texts.append(text(number));
        }
        QCOMPARE(texts, expected);
    }

    void parseList_notANumber_isReported()
    {
        const auto parsed = Statistics::parseList(QStringLiteral("1 two 3"), QLocale::c());
        QVERIFY(parsed.has_value() == false);
        QCOMPARE(parsed.error(), QStringLiteral("two"));
    }
};

QTEST_MAIN(TstStatistics)
#include "tst_statistics.moc"
