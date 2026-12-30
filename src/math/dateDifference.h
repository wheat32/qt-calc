#pragma once

// dateDifference.h
// What the Date calculation mode works out.

#include <QDate>

namespace DateDifference
{
// The time between two dates the way people say it, "1 year, 2 months, 3
// weeks, 4 days", and as days alone.
struct Difference
{
    int years = 0;
    int months = 0;
    int weeks = 0;
    int days = 0;
    qint64 totalDays = 0;
};

// The order of the dates does not matter.
[[nodiscard]] Difference between(const QDate& a, const QDate& b);

// Adds, or with `subtract` takes off, years and months first and then days.
// Invalid when the result is outside the dates Qt can represent.
[[nodiscard]] QDate moved(const QDate& start, int years, int months, int days, bool subtract);
} // namespace DateDifference
