#include <QtTest/QtTest>

#include "math/constants.h"

class TstConstants : public QObject
{
    Q_OBJECT

private slots:
    void all_haveReadableValues()
    {
        QVERIFY(Constants::all().isEmpty() == false);
        for (const Constants::Constant& constant : Constants::all())
        {
            QVERIFY2(Number::fromString(QString::fromLatin1(constant.value)).has_value(), constant.name);
            QVERIFY2(Constants::value(constant).isZero() == false, constant.name);
        }
    }

    void all_piIsPi()
    {
        const Number difference = *Math::subtract(Constants::value(Constants::all().constFirst()), Number::pi());
        QVERIFY(*Math::absolute(difference) < *Number::fromString(QStringLiteral("1e-79")));
    }

    void matches_everyWordInAnyField()
    {
        const auto count = [](const QString& query)
        {
            return std::ranges::count_if(Constants::all(), [&query](const Constants::Constant& constant)
            {
                return Constants::matches(constant, query);
            });
        };
        QCOMPARE(count(QString()), Constants::all().size());
        QCOMPARE(count(QStringLiteral("SPEED light")), 1);
        QCOMPARE(count(QStringLiteral("N_A")), 1);
        QVERIFY(count(QStringLiteral("planck")) >= 5);
        QCOMPARE(count(QStringLiteral("no such constant")), 0);
    }
};

QTEST_MAIN(TstConstants)
#include "tst_constants.moc"
