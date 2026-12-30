#include <QtTest/QtTest>

#include "math/dateDifference.h"

class TstDateDifference : public QObject
{
    Q_OBJECT

private slots:
    void between_data()
    {
        QTest::addColumn<QDate>("a");
        QTest::addColumn<QDate>("b");
        QTest::addColumn<QList<int>>("parts"); // years, months, weeks, days
        QTest::addColumn<int>("total");
        QTest::newRow("same") << QDate(2026, 5, 1) << QDate(2026, 5, 1) << QList<int>{0, 0, 0, 0} << 0;
        QTest::newRow("days") << QDate(2026, 5, 1) << QDate(2026, 5, 11) << QList<int>{0, 0, 1, 3} << 10;
        QTest::newRow("mixed") << QDate(2024, 1, 15) << QDate(2026, 3, 20) << QList<int>{2, 2, 0, 5} << 795;
        QTest::newRow("backwards") << QDate(2026, 3, 20) << QDate(2024, 1, 15) << QList<int>{2, 2, 0, 5} << 795;
        QTest::newRow("month end") << QDate(2026, 1, 31) << QDate(2026, 2, 28) << QList<int>{0, 1, 0, 0} << 28;
        QTest::newRow("leap day") << QDate(2024, 2, 29) << QDate(2025, 2, 28) << QList<int>{1, 0, 0, 0} << 365;
    }

    void between()
    {
        QFETCH(const QDate, a);
        QFETCH(const QDate, b);
        QFETCH(const QList<int>, parts);
        QFETCH(const int, total);
        const DateDifference::Difference difference = DateDifference::between(a, b);
        const QList<int> actual = {difference.years, difference.months, difference.weeks, difference.days};
        QCOMPARE(actual, parts);
        QCOMPARE(difference.totalDays, total);
    }

    void moved_bothWays()
    {
        QCOMPARE(DateDifference::moved(QDate(2026, 1, 31), 0, 1, 0, false), QDate(2026, 2, 28));
        QCOMPARE(DateDifference::moved(QDate(2026, 1, 31), 1, 1, 1, false), QDate(2027, 3, 1));
        QCOMPARE(DateDifference::moved(QDate(2026, 3, 1), 0, 0, 1, true), QDate(2026, 2, 28));
        QCOMPARE(DateDifference::moved(QDate(2024, 2, 29), 1, 0, 0, true), QDate(2023, 2, 28));
    }
};

QTEST_MAIN(TstDateDifference)
#include "tst_dateDifference.moc"
