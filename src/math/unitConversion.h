#pragma once

// unitConversion.h
// The converter's categories, their units, and converting between them.

#include <QList>
#include <QString>

#include "number.h"

namespace UnitConversion
{
enum class Category
{
    Volume,
    Length,
    Weight,
    Temperature,
    Energy,
    Area,
    Speed,
    Time,
    Power,
    Data,
    Pressure,
    Angle,
};

struct Unit
{
    const char* id;     // saved in the settings, never shown
    const char* name;   // untranslated, see unitName()
    const char* symbol; // "km"
    // One of this unit in the category's base unit: a decimal number, or a
    // quotient of two ("5/9"). Empty for the temperatures, whose zero points
    // differ too, and for the angles that involve pi.
    const char* factor;
};

// In the order the converter lists them.
[[nodiscard]] const QList<Unit>& units(Category category);
// The units a category starts with, as indexes into units().
struct DefaultUnits
{
    int from = 0;
    int to = 0;
};
[[nodiscard]] DefaultUnits defaultUnits(Category category);

[[nodiscard]] QString unitName(const Unit& unit);

// Whether negative values make sense, so the converter offers the +/- key.
[[nodiscard]] bool allowsNegative(Category category);

// `value` in the unit at index `from`, in the unit at index `to`.
[[nodiscard]] MathResult convert(Category category, int from, int to, const Number& value);

// Up to `count` other units in which `value` is a handy number, best first:
// what "about equal to" shows. Indexes into units().
struct Equivalent
{
    int unit = 0;
    Number value;
};
[[nodiscard]] QList<Equivalent> equivalents(Category category, int from, int to, const Number& value, int count);
} // namespace UnitConversion
