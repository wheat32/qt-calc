#include "appearanceParsing.h"

#include <QStringList>

#include <cmath>

namespace
{
constexpr uint PORTAL_PREFERS_DARK  = 1;
constexpr uint PORTAL_PREFERS_LIGHT = 2;

constexpr int COLOR_CHANNELS = 3;
constexpr int CHANNEL_MAX = 255;

struct NamedColor
{
    const char* name;
    QColor color;
};

// libadwaita's accent colors.
constexpr NamedColor GNOME_ACCENTS[] = {
    {"blue", QColor(0x35, 0x84, 0xe4)},   {"teal", QColor(0x21, 0x90, 0xa4)},
    {"green", QColor(0x3a, 0x94, 0x4a)},  {"yellow", QColor(0xc8, 0x88, 0x00)},
    {"orange", QColor(0xed, 0x5b, 0x00)}, {"red", QColor(0xe6, 0x2d, 0x42)},
    {"pink", QColor(0xd5, 0x61, 0x99)},   {"purple", QColor(0x91, 0x41, 0xac)},
    {"slate", QColor(0x6f, 0x83, 0x96)},
};

// The WCAG relative luminance at which black and white text have the same
// contrast with the background.
constexpr double EQUAL_CONTRAST_LUMINANCE = 0.179;

// "61,174,233", with an optional alpha that is ignored, or "#3daee9".
std::optional<QColor> parseColor(const QString& text)
{
    if (text.startsWith(QLatin1Char('#')) == true)
    {
        const QColor color = QColor::fromString(text);
        return color.isValid() == true ? std::optional(color) : std::nullopt;
    }
    const QStringList parts = text.split(QLatin1Char(','));
    if (parts.size() < COLOR_CHANNELS) return std::nullopt;
    int channels[COLOR_CHANNELS] = {};
    for (int i = 0; i < COLOR_CHANNELS; ++i)
    {
        bool ok = false;
        channels[i] = parts.at(i).trimmed().toInt(&ok);
        if (ok == false || channels[i] < 0 || channels[i] > CHANNEL_MAX) return std::nullopt;
    }
    return QColor(channels[0], channels[1], channels[2]);
}

// How WCAG makes sRGB channels linear and weighs them for the luminance.
constexpr double LINEAR_LIMIT   = 0.03928;
constexpr double LINEAR_DIVISOR = 12.92;
constexpr double OFFSET         = 0.055;
constexpr double GAMMA          = 2.4;
constexpr double RED_WEIGHT     = 0.2126;
constexpr double GREEN_WEIGHT   = 0.7152;
constexpr double BLUE_WEIGHT    = 0.0722;

// One channel of the sRGB color space made linear.
double linearChannel(const double value)
{
    return value <= LINEAR_LIMIT ? value / LINEAR_DIVISOR : std::pow((value + OFFSET) / (1.0 + OFFSET), GAMMA);
}
} // namespace

namespace AppearanceParsing
{
std::optional<QColor> accentFromPortal(const double red, const double green, const double blue)
{
    for (const double channel : {red, green, blue})
    {
        if ((channel >= 0.0 && channel <= 1.0) == false) return std::nullopt;
    }
    return QColor::fromRgbF(static_cast<float>(red), static_cast<float>(green), static_cast<float>(blue));
}

std::optional<bool> darkFromPortal(const uint value)
{
    if (value == PORTAL_PREFERS_DARK) return true;
    if (value == PORTAL_PREFERS_LIGHT) return false;
    return std::nullopt;
}

std::optional<QColor> accentFromKdeGlobals(const QString& contents)
{
    std::optional<QColor> chosen;
    std::optional<QColor> ofScheme;
    QString group;
    for (const QString& rawLine : contents.split(QLatin1Char('\n')))
    {
        const QString line = rawLine.trimmed();
        if (line.startsWith(QLatin1Char('[')) == true)
        {
            group = line;
            continue;
        }
        const qsizetype equals = line.indexOf(QLatin1Char('='));
        if (equals < 0) continue;
        const QString key = line.first(equals).trimmed();
        const QString value = line.sliced(equals + 1).trimmed();
        if (group == QLatin1String("[General]") && key == QLatin1String("AccentColor"))
        {
            chosen = parseColor(value);
        }
        else if (group == QLatin1String("[Colors:Selection]") && key == QLatin1String("BackgroundNormal"))
        {
            ofScheme = parseColor(value);
        }
    }
    return chosen.has_value() == true ? chosen : ofScheme;
}

std::optional<QColor> accentFromGsettings(const QString& output)
{
    QString name = output.trimmed();
    name.remove(QLatin1Char('\''));
    for (const NamedColor& accent : GNOME_ACCENTS)
    {
        if (name == QLatin1String(accent.name))
        {
            return accent.color;
        }
    }
    return std::nullopt;
}

QColor textColorOn(const QColor& background)
{
    const double luminance = RED_WEIGHT * linearChannel(background.redF())
        + GREEN_WEIGHT * linearChannel(background.greenF()) + BLUE_WEIGHT * linearChannel(background.blueF());
    return luminance > EQUAL_CONTRAST_LUMINANCE ? QColor(Qt::black) : QColor(Qt::white);
}
} // namespace AppearanceParsing
