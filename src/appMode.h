#pragma once

// appMode.h
// The app's modes, in the order the navigation menu lists them, with the
// names they are saved under. Their titles are the menu's (navigationPane).

#include <QList>
#include <QString>

#include "math/unitConversion.h"

struct AppMode
{
    enum class Kind
    {
        Standard,
        Scientific,
        Expression,
        Graphing,
        Programmer,
        Date,
        Statistics,
        Converter,
        Settings,
    };

    Kind kind = Kind::Standard;
    // Which converter; only for Kind::Converter.
    UnitConversion::Category category = UnitConversion::Category::Volume;

    friend bool operator==(const AppMode& a, const AppMode& b)
    {
        return a.kind == b.kind && (a.kind != Kind::Converter || a.category == b.category);
    }

    // "scientific", or "converter-length" for a converter.
    [[nodiscard]] QString id() const;
    // The reverse; Standard for anything unrecognized.
    static AppMode fromId(const QString& id);

    // Every mode but the settings, in the menu's order.
    static const QList<AppMode>& all();
};
