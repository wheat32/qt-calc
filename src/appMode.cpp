#include "appMode.h"

namespace
{
using Category = UnitConversion::Category;

const QString CONVERTER_PREFIX = QStringLiteral("converter-");

QString categoryId(const Category category)
{
    switch (category)
    {
        case Category::Volume:
            return QStringLiteral("volume");

        case Category::Length:
            return QStringLiteral("length");

        case Category::Weight:
            return QStringLiteral("weight");

        case Category::Temperature:
            return QStringLiteral("temperature");

        case Category::Energy:
            return QStringLiteral("energy");

        case Category::Area:
            return QStringLiteral("area");

        case Category::Speed:
            return QStringLiteral("speed");

        case Category::Time:
            return QStringLiteral("time");

        case Category::Power:
            return QStringLiteral("power");

        case Category::Data:
            return QStringLiteral("data");

        case Category::Pressure:
            return QStringLiteral("pressure");

        case Category::Angle:
            break;
    }
    return QStringLiteral("angle");
}
} // namespace

QString AppMode::id() const
{
    switch (kind)
    {
        case Kind::Standard:
            return QStringLiteral("standard");

        case Kind::Scientific:
            return QStringLiteral("scientific");

        case Kind::Expression:
            return QStringLiteral("expression");

        case Kind::Graphing:
            return QStringLiteral("graphing");

        case Kind::Programmer:
            return QStringLiteral("programmer");

        case Kind::Date:
            return QStringLiteral("date");

        case Kind::Statistics:
            return QStringLiteral("statistics");

        case Kind::Converter:
            return CONVERTER_PREFIX + categoryId(category);

        case Kind::Settings:
            break;
    }
    return QStringLiteral("settings");
}

// static
AppMode AppMode::fromId(const QString& id)
{
    for (const AppMode& mode : all())
    {
        if (mode.id() == id)
        {
            return mode;
        }
    }
    return AppMode();
}

// static
const QList<AppMode>& AppMode::all()
{
    static const QList<AppMode> modes = {
        {Kind::Standard},
        {Kind::Scientific},
        {Kind::Expression},
        {Kind::Graphing},
        {Kind::Programmer},
        {Kind::Date},
        {Kind::Statistics},
        {Kind::Converter, Category::Volume},
        {Kind::Converter, Category::Length},
        {Kind::Converter, Category::Weight},
        {Kind::Converter, Category::Temperature},
        {Kind::Converter, Category::Energy},
        {Kind::Converter, Category::Area},
        {Kind::Converter, Category::Speed},
        {Kind::Converter, Category::Time},
        {Kind::Converter, Category::Power},
        {Kind::Converter, Category::Data},
        {Kind::Converter, Category::Pressure},
        {Kind::Converter, Category::Angle},
    };
    return modes;
}
