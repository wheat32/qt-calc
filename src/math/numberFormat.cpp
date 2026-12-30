#include "numberFormat.h"

namespace
{
constexpr int GROUP_SIZE = 3;

// Numbers this small or smaller switch to 1e-7 once their digits no longer
// fit behind the leading zeros.
constexpr qint64 SMALLEST_PLAIN_EXPONENT = -6;

QString grouped(const QString& integerDigits, const QLocale& locale)
{
    const QString separator = locale.groupSeparator();
    QString result;
    const qsizetype count = integerDigits.size();
    for (qsizetype i = 0; i < count; ++i)
    {
        if (i > 0 && (count - i) % GROUP_SIZE == 0)
        {
            result += separator;
        }
        result += integerDigits.at(i);
    }
    return result;
}

// With the locale's own digits: ۱۲۳ in Persian.
QString withLocalDigits(const QString& text, const QLocale& locale)
{
    const QString zero = locale.zeroDigit();
    if (zero.size() != 1 || zero == QLatin1String("0"))
    {
        return text;
    }
    QString result = text;
    for (QChar& c : result)
    {
        if (c >= QLatin1Char('0') && c <= QLatin1Char('9'))
        {
            c = QChar(zero.at(0).unicode() + c.digitValue());
        }
    }
    return result;
}

QString scientificText(const Number::Digits& value, const QLocale& locale)
{
    QString text = value.digits.first(1);
    if (value.digits.size() > 1)
    {
        text += locale.decimalPoint() + value.digits.sliced(1);
    }
    text += QLatin1Char('e');
    text += value.exponent < 0 ? QLatin1Char('-') : QLatin1Char('+');
    text += QString::number(qAbs(value.exponent));
    return text;
}
} // namespace

namespace NumberFormat
{
QString decimalPoint(const QLocale& locale)
{
    return locale.decimalPoint();
}

QString format(const Number& value, const Options& options, const QLocale& locale)
{
    const bool fixed = options.decimals != Options::AUTO_DECIMALS;
    const Number shown = fixed == true ? value.rounded(options.decimals) : value;
    const Number::Digits parts = shown.toDigits(options.digits);
    const qsizetype count = parts.digits.size();

    const bool tooLarge = parts.exponent >= options.digits;
    // Leading zeros count as digits here: 0.0001220703125 still fits.
    const bool tooSmall = parts.exponent < SMALLEST_PLAIN_EXPONENT && count - parts.exponent > options.digits;
    const QString sign = parts.negative == true ? QStringLiteral("-") : QString();
    if (options.scientific == true || tooLarge == true || (tooSmall == true && fixed == false))
    {
        return withLocalDigits(sign + scientificText(parts, locale), locale);
    }

    QString integerPart;
    QString fraction;
    if (parts.exponent < 0)
    {
        integerPart = QStringLiteral("0");
        fraction = QString(-parts.exponent - 1, QLatin1Char('0')) + parts.digits;
    }
    else
    {
        const qsizetype integerCount = parts.exponent + 1;
        integerPart = parts.digits.first(qMin(count, integerCount)).leftJustified(integerCount, QLatin1Char('0'));
        fraction = count > integerCount ? parts.digits.sliced(integerCount) : QString();
    }
    if (fixed == true)
    {
        fraction = fraction.leftJustified(options.decimals, QLatin1Char('0'));
    }

    QString text = sign + (options.grouping == true ? grouped(integerPart, locale) : integerPart);
    if (fraction.isEmpty() == false)
    {
        text += locale.decimalPoint() + fraction;
    }
    return withLocalDigits(text, locale);
}

QString formatTyped(const QString& digits, const QLocale& locale, const bool grouping)
{
    QString rest = digits;
    QString sign;
    if (rest.startsWith(QLatin1Char('-')) == true)
    {
        sign = QStringLiteral("-");
        rest.remove(0, 1);
    }
    const qsizetype exponentAt = rest.indexOf(QLatin1Char('e'));
    const QString exponent = exponentAt < 0 ? QString() : rest.sliced(exponentAt);
    const QString mantissa = exponentAt < 0 ? rest : rest.first(exponentAt);
    const qsizetype pointAt = mantissa.indexOf(QLatin1Char('.'));
    const QString integerPart = pointAt < 0 ? mantissa : mantissa.first(pointAt);

    QString text = sign + (grouping == true ? grouped(integerPart, locale) : integerPart);
    if (pointAt >= 0)
    {
        text += locale.decimalPoint() + mantissa.sliced(pointAt + 1);
    }
    return withLocalDigits(text + exponent, locale);
}

QString toNeutral(const QString& text, const QLocale& locale)
{
    QString neutral = text.trimmed();
    neutral.replace(QChar(0x2212), QLatin1Char('-')); // the typographic minus sign
    neutral.remove(QLatin1Char(' '));
    neutral.remove(QChar(QChar::Nbsp));
    neutral.remove(QChar(0x202F)); // the narrow space some locales group with
    neutral.remove(locale.groupSeparator());
    neutral.replace(locale.decimalPoint(), QStringLiteral("."));
    for (QChar& c : neutral)
    {
        if (c.isDigit() == true)
        {
            c = QChar(QLatin1Char('0').unicode() + c.digitValue());
        }
    }
    return neutral;
}
} // namespace NumberFormat
