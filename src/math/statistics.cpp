#include "statistics.h"

#include <QRegularExpression>

#include <algorithm>

#include "numberFormat.h"

namespace Statistics
{
std::expected<Summary, MathError> summarize(const QList<Number>& data)
{
    Summary summary;
    summary.count = static_cast<int>(data.size());
    if (data.isEmpty() == true)
    {
        return summary;
    }

    for (const Number& value : data)
    {
        const MathResult sum = Math::add(summary.sum, value);
        const MathResult square = Math::square(value);
        if (sum.has_value() == false || square.has_value() == false)
        {
            return std::unexpected(MathError::Overflow);
        }
        const MathResult squares = Math::add(summary.sumOfSquares, *square);
        if (squares.has_value() == false)
        {
            return std::unexpected(MathError::Overflow);
        }
        summary.sum = *sum;
        summary.sumOfSquares = *squares;
    }

    const Number count(summary.count);
    const MathResult mean = Math::divide(summary.sum, count);
    if (mean.has_value() == false)
    {
        return std::unexpected(mean.error());
    }
    summary.mean = *mean;

    QList<Number> sorted = data;
    std::ranges::sort(sorted, [](const Number& a, const Number& b) { return a < b; });
    summary.minimum = sorted.constFirst();
    summary.maximum = sorted.constLast();
    const qsizetype middle = sorted.size() / 2;
    if (sorted.size() % 2 == 1)
    {
        summary.median = sorted.at(middle);
    }
    else
    {
        const MathResult pair = Math::add(sorted.at(middle - 1), sorted.at(middle));
        summary.median = pair.has_value() == true ? *Math::divide(*pair, Number(2)) : sorted.at(middle);
    }

    // From the distances to the mean, which stays exact where the difference
    // of two large sums of squares would not.
    Number distances;
    for (const Number& value : data)
    {
        const MathResult square = Math::square(*Math::subtract(value, *mean));
        const MathResult total = square.has_value() == true ? Math::add(distances, *square) : square;
        if (total.has_value() == false)
        {
            return std::unexpected(total.error());
        }
        distances = *total;
    }
    summary.populationDeviation = *Math::squareRoot(*Math::divide(distances, count));
    if (summary.count > 1)
    {
        summary.sampleDeviation = *Math::squareRoot(*Math::divide(distances, Number(summary.count - 1)));
    }
    return summary;
}

std::expected<QList<Number>, QString> parseList(const QString& text, const QLocale& locale)
{
    static const QRegularExpression SEPARATORS(QStringLiteral("[\\s;]+"));
    static const QRegularExpression SEPARATORS_WITH_COMMA(QStringLiteral("[\\s;,]+"));
    const bool decimalComma = NumberFormat::decimalPoint(locale) == QLatin1String(",");
    QList<Number> numbers;
    for (const QString& part : text.split(decimalComma == true ? SEPARATORS : SEPARATORS_WITH_COMMA,
                                          Qt::SkipEmptyParts))
    {
        const std::optional<Number> number = Number::fromString(NumberFormat::toNeutral(part, locale));
        if (number.has_value() == false)
        {
            return std::unexpected(part);
        }
        numbers.append(*number);
    }
    return numbers;
}
} // namespace Statistics
