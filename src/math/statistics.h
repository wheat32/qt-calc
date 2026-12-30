#pragma once

// statistics.h
// The summary the Statistics mode shows for a list of numbers.

#include <QList>
#include <QLocale>
#include <QString>

#include <optional>

#include "number.h"

namespace Statistics
{
struct Summary
{
    int count = 0;
    Number sum;
    Number sumOfSquares;
    // Without any numbers there is none of these; a sample of one has no
    // standard deviation either.
    std::optional<Number> mean;
    std::optional<Number> median;
    std::optional<Number> minimum;
    std::optional<Number> maximum;
    std::optional<Number> populationDeviation; // divides by n
    std::optional<Number> sampleDeviation;     // divides by n - 1
};

// MathError::Overflow when the numbers are too large to add up.
[[nodiscard]] std::expected<Summary, MathError> summarize(const QList<Number>& data);

// The numbers in typed or pasted text: "1, 2.5 3" or a column of a
// spreadsheet. They are separated by spaces, line breaks and semicolons, and
// by commas where the comma is not the decimal point. The part that is not a
// number when there is one.
[[nodiscard]] std::expected<QList<Number>, QString> parseList(const QString& text, const QLocale& locale);
} // namespace Statistics
