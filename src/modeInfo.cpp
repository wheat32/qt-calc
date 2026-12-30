#include "modeInfo.h"

#include <QCoreApplication>

namespace
{
QString categoryTitle(const UnitConversion::Category category)
{
    switch (category)
    {
        case UnitConversion::Category::Volume:
            return QCoreApplication::translate("ModeInfo", "Volume");

        case UnitConversion::Category::Length:
            return QCoreApplication::translate("ModeInfo", "Length");

        case UnitConversion::Category::Weight:
            return QCoreApplication::translate("ModeInfo", "Weight and mass");

        case UnitConversion::Category::Temperature:
            return QCoreApplication::translate("ModeInfo", "Temperature");

        case UnitConversion::Category::Energy:
            return QCoreApplication::translate("ModeInfo", "Energy");

        case UnitConversion::Category::Area:
            return QCoreApplication::translate("ModeInfo", "Area");

        case UnitConversion::Category::Speed:
            return QCoreApplication::translate("ModeInfo", "Speed");

        case UnitConversion::Category::Time:
            return QCoreApplication::translate("ModeInfo", "Time");

        case UnitConversion::Category::Power:
            //: Power as in watts.
            return QCoreApplication::translate("ModeInfo", "Power");

        case UnitConversion::Category::Data:
            //: Amounts of data, as in megabytes.
            return QCoreApplication::translate("ModeInfo", "Data");

        case UnitConversion::Category::Pressure:
            return QCoreApplication::translate("ModeInfo", "Pressure");

        case UnitConversion::Category::Angle:
            return QCoreApplication::translate("ModeInfo", "Angle");
    }
    return QString();
}

QString categoryIcon(const UnitConversion::Category category)
{
    switch (category)
    {
        case UnitConversion::Category::Volume:
            return QStringLiteral("cup-straw");

        case UnitConversion::Category::Length:
            return QStringLiteral("rulers");

        case UnitConversion::Category::Weight:
            return QStringLiteral("box-seam");

        case UnitConversion::Category::Temperature:
            return QStringLiteral("thermometer-half");

        case UnitConversion::Category::Energy:
            return QStringLiteral("fire");

        case UnitConversion::Category::Area:
            return QStringLiteral("bounding-box");

        case UnitConversion::Category::Speed:
            return QStringLiteral("speedometer2");

        case UnitConversion::Category::Time:
            return QStringLiteral("stopwatch");

        case UnitConversion::Category::Power:
            return QStringLiteral("lightning-charge");

        case UnitConversion::Category::Data:
            return QStringLiteral("device-hdd");

        case UnitConversion::Category::Pressure:
            return QStringLiteral("arrows-collapse");

        case UnitConversion::Category::Angle:
            return QStringLiteral("compass");
    }
    return QString();
}
} // namespace

namespace ModeInfo
{
QString title(const AppMode& mode)
{
    switch (mode.kind)
    {
        case AppMode::Kind::Standard:
            //: The calculator mode for everyday calculations.
            return QCoreApplication::translate("ModeInfo", "Standard");

        case AppMode::Kind::Scientific:
            return QCoreApplication::translate("ModeInfo", "Scientific");

        case AppMode::Kind::Expression:
            //: The calculator mode for typing whole expressions such as 2*(3+4).
            return QCoreApplication::translate("ModeInfo", "Expression");

        case AppMode::Kind::Graphing:
            return QCoreApplication::translate("ModeInfo", "Graphing");

        case AppMode::Kind::Programmer:
            return QCoreApplication::translate("ModeInfo", "Programmer");

        case AppMode::Kind::Date:
            return QCoreApplication::translate("ModeInfo", "Date calculation");

        case AppMode::Kind::Statistics:
            return QCoreApplication::translate("ModeInfo", "Statistics");

        case AppMode::Kind::Converter:
            return categoryTitle(mode.category);

        case AppMode::Kind::Settings:
            return QCoreApplication::translate("ModeInfo", "Settings");
    }
    return QString();
}

QString icon(const AppMode& mode)
{
    switch (mode.kind)
    {
        case AppMode::Kind::Standard:
            return QStringLiteral("calculator");

        case AppMode::Kind::Scientific:
            return QStringLiteral("superscript");

        case AppMode::Kind::Expression:
            return QStringLiteral("input-cursor-text");

        case AppMode::Kind::Graphing:
            return QStringLiteral("graph-up");

        case AppMode::Kind::Programmer:
            return QStringLiteral("code-slash");

        case AppMode::Kind::Date:
            return QStringLiteral("calendar3");

        case AppMode::Kind::Statistics:
            return QStringLiteral("bar-chart");

        case AppMode::Kind::Converter:
            return categoryIcon(mode.category);

        case AppMode::Kind::Settings:
            return QStringLiteral("gear");
    }
    return QString();
}
} // namespace ModeInfo
