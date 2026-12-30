#include "unitConversion.h"

#include <QCoreApplication>
#include <QStringList>

#include <algorithm>
#include <cmath>

namespace
{
using UnitConversion::Category;
using UnitConversion::Unit;

constexpr const char* CONTEXT = "Units";

// The handiest number to show for "about equal to" is a two-digit one.
constexpr double IDEAL_MAGNITUDE = 1.0;
// Anything further than this many powers of ten from it is not handy at all.
constexpr double MAX_MAGNITUDE_DISTANCE = 4.0;

// Base units: liter, meter, gram, joule, square meter, meter per second,
// second, watt, byte and pascal.
const QList<Unit> VOLUME = {
    {"milliliter", QT_TRANSLATE_NOOP("Units", "Milliliters"), "mL", "0.001"},
    {"cubic-centimeter", QT_TRANSLATE_NOOP("Units", "Cubic centimeters"), "cm³", "0.001"},
    {"liter", QT_TRANSLATE_NOOP("Units", "Liters"), "L", "1"},
    {"cubic-meter", QT_TRANSLATE_NOOP("Units", "Cubic meters"), "m³", "1000"},
    {"teaspoon-us", QT_TRANSLATE_NOOP("Units", "Teaspoons (US)"), "tsp", "0.00492892159375"},
    {"tablespoon-us", QT_TRANSLATE_NOOP("Units", "Tablespoons (US)"), "tbsp", "0.01478676478125"},
    {"fluid-ounce-us", QT_TRANSLATE_NOOP("Units", "Fluid ounces (US)"), "fl oz", "0.0295735295625"},
    {"cup-us", QT_TRANSLATE_NOOP("Units", "Cups (US)"), "cup", "0.2365882365"},
    {"pint-us", QT_TRANSLATE_NOOP("Units", "Pints (US)"), "pt", "0.473176473"},
    {"quart-us", QT_TRANSLATE_NOOP("Units", "Quarts (US)"), "qt", "0.946352946"},
    {"gallon-us", QT_TRANSLATE_NOOP("Units", "Gallons (US)"), "gal", "3.785411784"},
    {"cubic-inch", QT_TRANSLATE_NOOP("Units", "Cubic inches"), "in³", "0.016387064"},
    {"cubic-foot", QT_TRANSLATE_NOOP("Units", "Cubic feet"), "ft³", "28.316846592"},
    {"cubic-yard", QT_TRANSLATE_NOOP("Units", "Cubic yards"), "yd³", "764.554857984"},
    {"teaspoon-uk", QT_TRANSLATE_NOOP("Units", "Teaspoons (UK)"), "tsp (UK)", "0.0177581640625/3"},
    {"tablespoon-uk", QT_TRANSLATE_NOOP("Units", "Tablespoons (UK)"), "tbsp (UK)", "0.0177581640625"},
    {"fluid-ounce-uk", QT_TRANSLATE_NOOP("Units", "Fluid ounces (UK)"), "fl oz (UK)", "0.0284130625"},
    {"pint-uk", QT_TRANSLATE_NOOP("Units", "Pints (UK)"), "pt (UK)", "0.56826125"},
    {"quart-uk", QT_TRANSLATE_NOOP("Units", "Quarts (UK)"), "qt (UK)", "1.1365225"},
    {"gallon-uk", QT_TRANSLATE_NOOP("Units", "Gallons (UK)"), "gal (UK)", "4.54609"},
};

const QList<Unit> LENGTH = {
    {"angstrom", QT_TRANSLATE_NOOP("Units", "Angstroms"), "Å", "1e-10"},
    {"nanometer", QT_TRANSLATE_NOOP("Units", "Nanometers"), "nm", "1e-9"},
    {"micron", QT_TRANSLATE_NOOP("Units", "Microns"), "µm", "1e-6"},
    {"millimeter", QT_TRANSLATE_NOOP("Units", "Millimeters"), "mm", "0.001"},
    {"centimeter", QT_TRANSLATE_NOOP("Units", "Centimeters"), "cm", "0.01"},
    {"meter", QT_TRANSLATE_NOOP("Units", "Meters"), "m", "1"},
    {"kilometer", QT_TRANSLATE_NOOP("Units", "Kilometers"), "km", "1000"},
    {"inch", QT_TRANSLATE_NOOP("Units", "Inches"), "in", "0.0254"},
    {"foot", QT_TRANSLATE_NOOP("Units", "Feet"), "ft", "0.3048"},
    {"yard", QT_TRANSLATE_NOOP("Units", "Yards"), "yd", "0.9144"},
    {"mile", QT_TRANSLATE_NOOP("Units", "Miles"), "mi", "1609.344"},
    {"nautical-mile", QT_TRANSLATE_NOOP("Units", "Nautical miles"), "nmi", "1852"},
    {"light-year", QT_TRANSLATE_NOOP("Units", "Light-years"), "ly", "9460730472580800"},
};

const QList<Unit> WEIGHT = {
    {"carat", QT_TRANSLATE_NOOP("Units", "Carats"), "ct", "0.2"},
    {"milligram", QT_TRANSLATE_NOOP("Units", "Milligrams"), "mg", "0.001"},
    {"centigram", QT_TRANSLATE_NOOP("Units", "Centigrams"), "cg", "0.01"},
    {"decigram", QT_TRANSLATE_NOOP("Units", "Decigrams"), "dg", "0.1"},
    {"gram", QT_TRANSLATE_NOOP("Units", "Grams"), "g", "1"},
    {"dekagram", QT_TRANSLATE_NOOP("Units", "Dekagrams"), "dag", "10"},
    {"hectogram", QT_TRANSLATE_NOOP("Units", "Hectograms"), "hg", "100"},
    {"kilogram", QT_TRANSLATE_NOOP("Units", "Kilograms"), "kg", "1000"},
    {"tonne", QT_TRANSLATE_NOOP("Units", "Metric tonnes"), "t", "1000000"},
    {"ounce", QT_TRANSLATE_NOOP("Units", "Ounces"), "oz", "28.349523125"},
    {"pound", QT_TRANSLATE_NOOP("Units", "Pounds"), "lb", "453.59237"},
    {"stone", QT_TRANSLATE_NOOP("Units", "Stone"), "st", "6350.29318"},
    {"short-ton", QT_TRANSLATE_NOOP("Units", "Short tons (US)"), "ton (US)", "907184.74"},
    {"long-ton", QT_TRANSLATE_NOOP("Units", "Long tons (UK)"), "ton (UK)", "1016046.9088"},
};

const QList<Unit> TEMPERATURE = {
    {"celsius", QT_TRANSLATE_NOOP("Units", "Celsius"), "°C", ""},
    {"fahrenheit", QT_TRANSLATE_NOOP("Units", "Fahrenheit"), "°F", ""},
    {"kelvin", QT_TRANSLATE_NOOP("Units", "Kelvin"), "K", ""},
};
constexpr int CELSIUS = 0;
constexpr int FAHRENHEIT = 1;

const QList<Unit> ENERGY = {
    {"electronvolt", QT_TRANSLATE_NOOP("Units", "Electronvolts"), "eV", "1.602176634e-19"},
    {"joule", QT_TRANSLATE_NOOP("Units", "Joules"), "J", "1"},
    {"kilojoule", QT_TRANSLATE_NOOP("Units", "Kilojoules"), "kJ", "1000"},
    {"calorie", QT_TRANSLATE_NOOP("Units", "Thermal calories"), "cal", "4.184"},
    {"food-calorie", QT_TRANSLATE_NOOP("Units", "Food calories"), "kcal", "4184"},
    {"foot-pound", QT_TRANSLATE_NOOP("Units", "Foot-pounds"), "ft·lb", "1.3558179483314004"},
    {"btu", QT_TRANSLATE_NOOP("Units", "British thermal units"), "BTU", "1055.05585262"},
    {"watt-hour", QT_TRANSLATE_NOOP("Units", "Watt-hours"), "Wh", "3600"},
    {"kilowatt-hour", QT_TRANSLATE_NOOP("Units", "Kilowatt-hours"), "kWh", "3600000"},
};

const QList<Unit> AREA = {
    {"square-millimeter", QT_TRANSLATE_NOOP("Units", "Square millimeters"), "mm²", "0.000001"},
    {"square-centimeter", QT_TRANSLATE_NOOP("Units", "Square centimeters"), "cm²", "0.0001"},
    {"square-meter", QT_TRANSLATE_NOOP("Units", "Square meters"), "m²", "1"},
    {"hectare", QT_TRANSLATE_NOOP("Units", "Hectares"), "ha", "10000"},
    {"square-kilometer", QT_TRANSLATE_NOOP("Units", "Square kilometers"), "km²", "1000000"},
    {"square-inch", QT_TRANSLATE_NOOP("Units", "Square inches"), "in²", "0.00064516"},
    {"square-foot", QT_TRANSLATE_NOOP("Units", "Square feet"), "ft²", "0.09290304"},
    {"square-yard", QT_TRANSLATE_NOOP("Units", "Square yards"), "yd²", "0.83612736"},
    {"acre", QT_TRANSLATE_NOOP("Units", "Acres"), "ac", "4046.8564224"},
    {"square-mile", QT_TRANSLATE_NOOP("Units", "Square miles"), "mi²", "2589988.110336"},
};

const QList<Unit> SPEED = {
    {"centimeter-per-second", QT_TRANSLATE_NOOP("Units", "Centimeters per second"), "cm/s", "0.01"},
    {"meter-per-second", QT_TRANSLATE_NOOP("Units", "Meters per second"), "m/s", "1"},
    {"kilometer-per-hour", QT_TRANSLATE_NOOP("Units", "Kilometers per hour"), "km/h", "5/18"},
    {"foot-per-second", QT_TRANSLATE_NOOP("Units", "Feet per second"), "ft/s", "0.3048"},
    {"mile-per-hour", QT_TRANSLATE_NOOP("Units", "Miles per hour"), "mph", "0.44704"},
    {"knot", QT_TRANSLATE_NOOP("Units", "Knots"), "kn", "1852/3600"},
    //: The speed of sound, at sea level and 20 °C.
    {"mach", QT_TRANSLATE_NOOP("Units", "Mach"), "M", "343.2"},
};

const QList<Unit> TIME = {
    {"microsecond", QT_TRANSLATE_NOOP("Units", "Microseconds"), "µs", "0.000001"},
    {"millisecond", QT_TRANSLATE_NOOP("Units", "Milliseconds"), "ms", "0.001"},
    {"second", QT_TRANSLATE_NOOP("Units", "Seconds"), "s", "1"},
    {"minute", QT_TRANSLATE_NOOP("Units", "Minutes"), "min", "60"},
    {"hour", QT_TRANSLATE_NOOP("Units", "Hours"), "h", "3600"},
    {"day", QT_TRANSLATE_NOOP("Units", "Days"), "d", "86400"},
    {"week", QT_TRANSLATE_NOOP("Units", "Weeks"), "wk", "604800"},
    {"year", QT_TRANSLATE_NOOP("Units", "Years"), "yr", "31557600"},
};

const QList<Unit> POWER = {
    {"watt", QT_TRANSLATE_NOOP("Units", "Watts"), "W", "1"},
    {"kilowatt", QT_TRANSLATE_NOOP("Units", "Kilowatts"), "kW", "1000"},
    {"horsepower-us", QT_TRANSLATE_NOOP("Units", "Horsepower (US)"), "hp", "745.69987158227022"},
    {"horsepower-metric", QT_TRANSLATE_NOOP("Units", "Horsepower (metric)"), "PS", "735.49875"},
    {"foot-pound-per-minute", QT_TRANSLATE_NOOP("Units", "Foot-pounds/minute"), "ft·lb/min", "1.3558179483314004/60"},
    {"btu-per-minute", QT_TRANSLATE_NOOP("Units", "BTUs/minute"), "BTU/min", "1055.05585262/60"},
};

const QList<Unit> DATA = {
    {"bit", QT_TRANSLATE_NOOP("Units", "Bits"), "b", "0.125"},
    {"nibble", QT_TRANSLATE_NOOP("Units", "Nibbles"), "nibble", "0.5"},
    {"byte", QT_TRANSLATE_NOOP("Units", "Bytes"), "B", "1"},
    {"kilobit", QT_TRANSLATE_NOOP("Units", "Kilobits"), "kb", "125"},
    {"kibibit", QT_TRANSLATE_NOOP("Units", "Kibibits"), "Kib", "128"},
    {"kilobyte", QT_TRANSLATE_NOOP("Units", "Kilobytes"), "kB", "1000"},
    {"kibibyte", QT_TRANSLATE_NOOP("Units", "Kibibytes"), "KiB", "1024"},
    {"megabit", QT_TRANSLATE_NOOP("Units", "Megabits"), "Mb", "125000"},
    {"mebibit", QT_TRANSLATE_NOOP("Units", "Mebibits"), "Mib", "131072"},
    {"megabyte", QT_TRANSLATE_NOOP("Units", "Megabytes"), "MB", "1000000"},
    {"mebibyte", QT_TRANSLATE_NOOP("Units", "Mebibytes"), "MiB", "1048576"},
    {"gigabit", QT_TRANSLATE_NOOP("Units", "Gigabits"), "Gb", "125000000"},
    {"gibibit", QT_TRANSLATE_NOOP("Units", "Gibibits"), "Gib", "134217728"},
    {"gigabyte", QT_TRANSLATE_NOOP("Units", "Gigabytes"), "GB", "1e9"},
    {"gibibyte", QT_TRANSLATE_NOOP("Units", "Gibibytes"), "GiB", "1073741824"},
    {"terabit", QT_TRANSLATE_NOOP("Units", "Terabits"), "Tb", "1.25e11"},
    {"tebibit", QT_TRANSLATE_NOOP("Units", "Tebibits"), "Tib", "137438953472"},
    {"terabyte", QT_TRANSLATE_NOOP("Units", "Terabytes"), "TB", "1e12"},
    {"tebibyte", QT_TRANSLATE_NOOP("Units", "Tebibytes"), "TiB", "1099511627776"},
    {"petabyte", QT_TRANSLATE_NOOP("Units", "Petabytes"), "PB", "1e15"},
    {"pebibyte", QT_TRANSLATE_NOOP("Units", "Pebibytes"), "PiB", "1125899906842624"},
    {"exabyte", QT_TRANSLATE_NOOP("Units", "Exabytes"), "EB", "1e18"},
    {"exbibyte", QT_TRANSLATE_NOOP("Units", "Exbibytes"), "EiB", "1152921504606846976"},
};

const QList<Unit> PRESSURE = {
    {"atmosphere", QT_TRANSLATE_NOOP("Units", "Atmospheres"), "atm", "101325"},
    {"bar", QT_TRANSLATE_NOOP("Units", "Bars"), "bar", "100000"},
    {"kilopascal", QT_TRANSLATE_NOOP("Units", "Kilopascals"), "kPa", "1000"},
    {"millimeter-of-mercury", QT_TRANSLATE_NOOP("Units", "Millimeters of mercury"), "mmHg", "133.322387415"},
    {"pascal", QT_TRANSLATE_NOOP("Units", "Pascals"), "Pa", "1"},
    {"psi", QT_TRANSLATE_NOOP("Units", "Pounds per square inch"), "psi", "4.4482216152605/0.00064516"},
};

const QList<Unit> ANGLE = {
    {"degree", QT_TRANSLATE_NOOP("Units", "Degrees"), "°", "1"},
    {"radian", QT_TRANSLATE_NOOP("Units", "Radians"), "rad", ""},
    {"gradian", QT_TRANSLATE_NOOP("Units", "Gradians"), "grad", "0.9"},
};

constexpr qint64 HALF_CIRCLE_DEGREES = 180;

const Number& kelvinOffset()
{
    static const Number offset = *Number::fromString(QStringLiteral("273.15"));
    return offset;
}

const Number& fahrenheitOffset()
{
    static const Number offset(32);
    return offset;
}

const Number& fahrenheitScale()
{
    static const Number scale = *Number::fromString(QStringLiteral("1.8"));
    return scale;
}

Number factorOf(const Unit& unit)
{
    const QString text = QString::fromLatin1(unit.factor);
    if (text.isEmpty() == true)
    {
        // Radians, the one unit whose size involves pi.
        return *Math::divide(Number(HALF_CIRCLE_DEGREES), Number::pi());
    }
    const QStringList parts = text.split(QLatin1Char('/'));
    const Number numerator = *Number::fromString(parts.constFirst());
    if (parts.size() == 1)
    {
        return numerator;
    }
    return *Math::divide(numerator, *Number::fromString(parts.constLast()));
}

MathResult convertTemperature(const int from, const int to, const Number& value)
{
    MathResult celsius = value;
    if (from == FAHRENHEIT)
    {
        celsius = Math::divide(*Math::subtract(value, fahrenheitOffset()), fahrenheitScale());
    }
    else if (from != CELSIUS)
    {
        celsius = Math::subtract(value, kelvinOffset());
    }
    if (celsius.has_value() == false || to == CELSIUS)
    {
        return celsius;
    }
    if (to == FAHRENHEIT)
    {
        const MathResult scaled = Math::multiply(*celsius, fahrenheitScale());
        return scaled.has_value() == true ? Math::add(*scaled, fahrenheitOffset()) : scaled;
    }
    return Math::add(*celsius, kelvinOffset());
}
} // namespace

namespace UnitConversion
{
const QList<Unit>& units(const Category category)
{
    switch (category)
    {
        case Category::Volume:
            return VOLUME;

        case Category::Length:
            return LENGTH;

        case Category::Weight:
            return WEIGHT;

        case Category::Temperature:
            return TEMPERATURE;

        case Category::Energy:
            return ENERGY;

        case Category::Area:
            return AREA;

        case Category::Speed:
            return SPEED;

        case Category::Time:
            return TIME;

        case Category::Power:
            return POWER;

        case Category::Data:
            return DATA;

        case Category::Pressure:
            return PRESSURE;

        case Category::Angle:
            break;
    }
    return ANGLE;
}

DefaultUnits defaultUnits(const Category category)
{
    const auto indexOf = [category](const QLatin1StringView id)
    {
        const QList<Unit>& all = units(category);
        for (int i = 0; i < all.size(); ++i)
        {
            if (id == QLatin1StringView(all.at(i).id))
            {
                return i;
            }
        }
        return 0;
    };
    const auto pair = [&indexOf](const char* from, const char* to)
    {
        return DefaultUnits{indexOf(QLatin1StringView(from)), indexOf(QLatin1StringView(to))};
    };
    switch (category)
    {
        case Category::Volume:
            return pair("milliliter", "teaspoon-us");

        case Category::Length:
            return pair("centimeter", "inch");

        case Category::Weight:
            return pair("kilogram", "pound");

        case Category::Temperature:
            return pair("celsius", "fahrenheit");

        case Category::Energy:
            return pair("joule", "food-calorie");

        case Category::Area:
            return pair("square-meter", "square-foot");

        case Category::Speed:
            return pair("kilometer-per-hour", "mile-per-hour");

        case Category::Time:
            return pair("hour", "minute");

        case Category::Power:
            return pair("kilowatt", "horsepower-us");

        case Category::Data:
            return pair("gigabyte", "megabyte");

        case Category::Pressure:
            return pair("atmosphere", "bar");

        case Category::Angle:
            break;
    }
    return pair("degree", "radian");
}

QString unitName(const Unit& unit)
{
    return QCoreApplication::translate(CONTEXT, unit.name);
}

bool allowsNegative(const Category category)
{
    return category == Category::Temperature || category == Category::Angle || category == Category::Power;
}

MathResult convert(const Category category, const int from, const int to, const Number& value)
{
    const QList<Unit>& all = units(category);
    if (from < 0 || from >= all.size() || to < 0 || to >= all.size())
    {
        return std::unexpected(MathError::InvalidInput);
    }
    if (from == to)
    {
        return value;
    }
    if (category == Category::Temperature)
    {
        return convertTemperature(from, to, value);
    }
    const MathResult inBase = Math::multiply(value, factorOf(all.at(from)));
    return inBase.has_value() == true ? Math::divide(*inBase, factorOf(all.at(to))) : inBase;
}

QList<Equivalent> equivalents(const Category category, const int from, const int to, const Number& value,
                              const int count)
{
    struct Candidate
    {
        Equivalent equivalent;
        double distance = 0.0;
    };
    QList<Candidate> candidates;
    if (value.isZero() == true) return {};
    const QList<Unit>& all = units(category);
    for (int i = 0; i < all.size(); ++i)
    {
        if (i == from || i == to) continue;
        const MathResult converted = convert(category, from, i, value);
        if (converted.has_value() == false || converted->isZero() == true) continue;
        const double magnitude = static_cast<double>(converted->toDigits(1).exponent);
        const double distance = std::abs(magnitude - IDEAL_MAGNITUDE);
        if (distance > MAX_MAGNITUDE_DISTANCE && category != Category::Temperature) continue;
        candidates.append({{i, *converted}, distance});
    }
    std::ranges::stable_sort(candidates, {}, &Candidate::distance);
    QList<Equivalent> result;
    for (const Candidate& candidate : candidates.first(qMin(candidates.size(), static_cast<qsizetype>(count))))
    {
        result.append(candidate.equivalent);
    }
    return result;
}
} // namespace UnitConversion
