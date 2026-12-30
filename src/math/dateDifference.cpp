#include "dateDifference.h"

#include <utility>

namespace
{
constexpr int MONTHS_PER_YEAR = 12;
constexpr int DAYS_PER_WEEK   = 7;
} // namespace

namespace DateDifference
{
Difference between(const QDate& a, const QDate& b)
{
    QDate first = a;
    QDate last = b;
    if (first > last)
    {
        std::swap(first, last);
    }
    // Whole months first, always counted from the first date: addMonths()
    // stops at the end of a shorter month, so January 31 plus one month is
    // the last day of February.
    int months = (last.year() - first.year()) * MONTHS_PER_YEAR + last.month() - first.month();
    if (first.addMonths(months) > last)
    {
        --months;
    }
    const int days = static_cast<int>(first.addMonths(months).daysTo(last));

    Difference difference;
    difference.years = months / MONTHS_PER_YEAR;
    difference.months = months % MONTHS_PER_YEAR;
    difference.weeks = days / DAYS_PER_WEEK;
    difference.days = days % DAYS_PER_WEEK;
    difference.totalDays = first.daysTo(last);
    return difference;
}

QDate moved(const QDate& start, const int years, const int months, const int days, const bool subtract)
{
    const int sign = subtract == true ? -1 : 1;
    return start.addMonths(sign * (years * MONTHS_PER_YEAR + months)).addDays(sign * days);
}
} // namespace DateDifference
