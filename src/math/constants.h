#pragma once

// constants.h
// The constants library: mathematical and physical constants that can be
// inserted into a calculation. The physical ones are the 2022 CODATA
// recommended values, the astronomical ones the IAU's nominal values.

#include <QList>
#include <QString>

#include "number.h"

namespace Constants
{
struct Constant
{
    const char* category; // untranslated, see categoryName()
    const char* name;     // untranslated, see name()
    const char* symbol;
    const char* value;    // a decimal number
    const char* unit;     // "m/s"; empty for a plain number
};

// Grouped by category, in the order to show them.
[[nodiscard]] const QList<Constant>& all();
[[nodiscard]] QString categoryName(const Constant& constant);
[[nodiscard]] QString name(const Constant& constant);
[[nodiscard]] Number value(const Constant& constant);
// Whether every word of `query` is in the constant's name, symbol, category or unit.
[[nodiscard]] bool matches(const Constant& constant, const QString& query);
} // namespace Constants
