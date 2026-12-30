#include <QtTest/QtTest>

#include <QSet>

#include "math/numberFormat.h"
#include "math/unitConversion.h"

using UnitConversion::Category;

namespace
{
constexpr Category CATEGORIES[] = {
    Category::Volume, Category::Length, Category::Weight, Category::Temperature, Category::Energy, Category::Area,
    Category::Speed,  Category::Time,   Category::Power,  Category::Data,        Category::Pressure, Category::Angle,
};

int indexOf(const Category category, const QString& id)
{
    const QList<UnitConversion::Unit>& units = UnitConversion::units(category);
    for (int i = 0; i < units.size(); ++i)
    {
        if (id == QLatin1String(units.at(i).id))
        {
            return i;
        }
    }
    return -1;
}

QString converted(const Category category, const char* value, const char* from, const char* to)
{
    const MathResult result = UnitConversion::convert(category, indexOf(category, QLatin1String(from)),
                                                      indexOf(category, QLatin1String(to)),
                                                      *Number::fromString(QLatin1String(value)));
    return result.has_value() == true ? NumberFormat::format(*result, NumberFormat::Options(), QLocale::c())
                                      : QStringLiteral("error");
}
} // namespace

class TstUnitConversion : public QObject
{
    Q_OBJECT

private slots:
    void convert_knownValues()
    {
        QCOMPARE(converted(Category::Length, "1", "mile", "kilometer"), QStringLiteral("1.609344"));
        QCOMPARE(converted(Category::Length, "12", "inch", "foot"), QStringLiteral("1"));
        QCOMPARE(converted(Category::Volume, "1", "gallon-us", "liter"), QStringLiteral("3.785411784"));
        QCOMPARE(converted(Category::Volume, "1", "gallon-uk", "pint-uk"), QStringLiteral("8"));
        QCOMPARE(converted(Category::Volume, "3", "teaspoon-uk", "tablespoon-uk"), QStringLiteral("1"));
        QCOMPARE(converted(Category::Volume, "3", "teaspoon-us", "tablespoon-us"), QStringLiteral("1"));
        QCOMPARE(converted(Category::Weight, "1", "stone", "pound"), QStringLiteral("14"));
        QCOMPARE(converted(Category::Weight, "1", "short-ton", "pound"), QStringLiteral("2,000"));
        QCOMPARE(converted(Category::Weight, "1", "long-ton", "pound"), QStringLiteral("2,240"));
        QCOMPARE(converted(Category::Area, "1", "square-mile", "acre"), QStringLiteral("640"));
        QCOMPARE(converted(Category::Speed, "36", "kilometer-per-hour", "meter-per-second"), QStringLiteral("10"));
        QCOMPARE(converted(Category::Speed, "1", "knot", "kilometer-per-hour"), QStringLiteral("1.852"));
        QCOMPARE(converted(Category::Time, "1", "week", "hour"), QStringLiteral("168"));
        QCOMPARE(converted(Category::Data, "1", "gibibyte", "mebibyte"), QStringLiteral("1,024"));
        QCOMPARE(converted(Category::Data, "8", "megabit", "megabyte"), QStringLiteral("1"));
        QCOMPARE(converted(Category::Energy, "1", "kilowatt-hour", "kilojoule"), QStringLiteral("3,600"));
        QCOMPARE(converted(Category::Pressure, "1", "atmosphere", "psi"), QStringLiteral("14.69594877551345"));
        QCOMPARE(converted(Category::Power, "1", "horsepower-us", "foot-pound-per-minute"), QStringLiteral("33,000"));
        QCOMPARE(converted(Category::Angle, "180", "degree", "radian"), QStringLiteral("3.141592653589793"));
        QCOMPARE(converted(Category::Angle, "90", "degree", "gradian"), QStringLiteral("100"));
    }

    void convert_temperatures()
    {
        QCOMPARE(converted(Category::Temperature, "100", "celsius", "fahrenheit"), QStringLiteral("212"));
        QCOMPARE(converted(Category::Temperature, "-40", "fahrenheit", "celsius"), QStringLiteral("-40"));
        QCOMPARE(converted(Category::Temperature, "0", "kelvin", "celsius"), QStringLiteral("-273.15"));
        QCOMPARE(converted(Category::Temperature, "32", "fahrenheit", "kelvin"), QStringLiteral("273.15"));
    }

    void convert_thereAndBack_isTheSameForEveryUnit()
    {
        const Number value = *Number::fromString(QStringLiteral("12.75"));
        for (const Category category : CATEGORIES)
        {
            const qsizetype count = UnitConversion::units(category).size();
            for (int unit = 0; unit < count; ++unit)
            {
                const MathResult there = UnitConversion::convert(category, 0, unit, value);
                QVERIFY(there.has_value());
                const MathResult back = UnitConversion::convert(category, unit, 0, *there);
                QCOMPARE(NumberFormat::format(*back, NumberFormat::Options(), QLocale::c()), QStringLiteral("12.75"));
            }
        }
    }

    void units_idsAreUniqueAndDefaultsDiffer()
    {
        for (const Category category : CATEGORIES)
        {
            QSet<QString> ids;
            for (const UnitConversion::Unit& unit : UnitConversion::units(category))
            {
                ids.insert(QString::fromLatin1(unit.id));
            }
            QCOMPARE(ids.size(), UnitConversion::units(category).size());
            const UnitConversion::DefaultUnits defaults = UnitConversion::defaultUnits(category);
            QVERIFY(defaults.from != defaults.to);
        }
    }

    void equivalents_leaveOutTheChosenUnits()
    {
        const int kilometer = indexOf(Category::Length, QStringLiteral("kilometer"));
        const int mile = indexOf(Category::Length, QStringLiteral("mile"));
        const QList<UnitConversion::Equivalent> result =
            UnitConversion::equivalents(Category::Length, kilometer, mile, Number(5), 2);
        QCOMPARE(result.size(), 2);
        for (const UnitConversion::Equivalent& equivalent : result)
        {
            QVERIFY(equivalent.unit != kilometer && equivalent.unit != mile);
        }
        QVERIFY(UnitConversion::equivalents(Category::Length, kilometer, mile, Number(), 2).isEmpty());
    }
};

QTEST_MAIN(TstUnitConversion)
#include "tst_unitConversion.moc"
