#include "themeManager.h"

#include <QApplication>
#include <QFile>
#include <QPalette>
#include <QStyleHints>

#include "appConfig.h"
#include "debug.h"
#include "platform/appearanceParsing.h"
#include "platform/desktopAppearance.h"

namespace
{
// How far a hovered or pressed accent button moves toward the window color.
constexpr double ACCENT_HOVER_SHARE   = 0.10;
constexpr double ACCENT_PRESSED_SHARE = 0.20;

// The accent color as text needs a lightness on the far side of these from
// the background's.
constexpr float DARK_THEME_MIN_LIGHTNESS  = 0.60F;
constexpr float LIGHT_THEME_MAX_LIGHTNESS = 0.42F;

// What stands in for an accent color on desktops without one.
constexpr QColor DARK_MONOCHROME_ACCENT(0xc8, 0xc8, 0xc8);
constexpr QColor LIGHT_MONOCHROME_ACCENT(0x55, 0x55, 0x55);

QColor mixed(const QColor& a, const QColor& b, const double share)
{
    const auto channel = [share](const int from, const int to)
    {
        return qRound(from + (to - from) * share);
    };
    return {channel(a.red(), b.red()), channel(a.green(), b.green()), channel(a.blue(), b.blue())};
}

QColor withLightness(const QColor& color, const float lightness)
{
    return QColor::fromHslF(qMax(0.0F, color.hslHueF()), color.hslSaturationF(), lightness).toRgb();
}

ThemeColors darkColors()
{
    ThemeColors colors;
    colors.dark = true;
    colors.window = QColor(0x20, 0x20, 0x20);
    colors.sheet = QColor(0x2c, 0x2c, 0x2c);
    colors.card = QColor(0x2b, 0x2b, 0x2b);
    colors.border = QColor(0x3d, 0x3d, 0x3d);
    colors.text = QColor(0xff, 0xff, 0xff);
    colors.textSecondary = QColor(0xa8, 0xa8, 0xa8);
    colors.textDisabled = QColor(0x64, 0x64, 0x64);
    colors.error = QColor(0xff, 0x99, 0xa4);
    colors.number = {QColor(0x3b, 0x3b, 0x3b), QColor(0x46, 0x46, 0x46), QColor(0x34, 0x34, 0x34)};
    colors.function = {QColor(0x32, 0x32, 0x32), QColor(0x3d, 0x3d, 0x3d), QColor(0x2b, 0x2b, 0x2b)};
    colors.subtle = {Qt::transparent, QColor(0x33, 0x33, 0x33), QColor(0x2b, 0x2b, 0x2b)};
    return colors;
}

ThemeColors lightColors()
{
    ThemeColors colors;
    colors.dark = false;
    colors.window = QColor(0xf3, 0xf3, 0xf3);
    colors.sheet = QColor(0xfa, 0xfa, 0xfa);
    colors.card = QColor(0xfb, 0xfb, 0xfb);
    colors.border = QColor(0xe0, 0xe0, 0xe0);
    colors.text = QColor(0x1a, 0x1a, 0x1a);
    colors.textSecondary = QColor(0x60, 0x60, 0x60);
    colors.textDisabled = QColor(0xa3, 0xa3, 0xa3);
    colors.error = QColor(0xc4, 0x2b, 0x1c);
    colors.number = {QColor(0xff, 0xff, 0xff), QColor(0xf0, 0xf0, 0xf0), QColor(0xe8, 0xe8, 0xe8)};
    colors.function = {QColor(0xf9, 0xf9, 0xf9), QColor(0xed, 0xed, 0xed), QColor(0xe6, 0xe6, 0xe6)};
    colors.subtle = {Qt::transparent, QColor(0xe9, 0xe9, 0xe9), QColor(0xe2, 0xe2, 0xe2)};
    return colors;
}

QPalette paletteFor(const ThemeColors& colors)
{
    QPalette palette;
    palette.setColor(QPalette::Window,          colors.window);
    palette.setColor(QPalette::WindowText,      colors.text);
    palette.setColor(QPalette::Base,            colors.number.normal);
    palette.setColor(QPalette::AlternateBase,   colors.function.normal);
    palette.setColor(QPalette::ToolTipBase,     colors.sheet);
    palette.setColor(QPalette::ToolTipText,     colors.text);
    palette.setColor(QPalette::Text,            colors.text);
    palette.setColor(QPalette::BrightText,      colors.error);
    palette.setColor(QPalette::Button,          colors.function.normal);
    palette.setColor(QPalette::ButtonText,      colors.text);
    palette.setColor(QPalette::Link,            colors.accentOnWindow);
    palette.setColor(QPalette::Highlight,       colors.accent.normal);
    palette.setColor(QPalette::HighlightedText, colors.accentText);
    palette.setColor(QPalette::PlaceholderText, colors.textSecondary);
    palette.setColor(QPalette::Mid,             colors.border);
    palette.setColor(QPalette::Dark,            colors.border);
    palette.setColor(QPalette::Midlight,        colors.function.hover);
#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
    palette.setColor(QPalette::Accent,          colors.accent.normal);
#endif
    for (const QPalette::ColorRole role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText})
    {
        palette.setColor(QPalette::Disabled, role, colors.textDisabled);
    }
    return palette;
}

// style.qss with the colors filled in for its @names.
QString styleSheetFor(const ThemeColors& colors)
{
    QFile file(QStringLiteral(":/style.qss"));
    if (file.open(QIODevice::ReadOnly | QIODevice::Text) == false)
    {
        return QString();
    }
    QString style = QString::fromUtf8(file.readAll());
    // Longer names first where one starts with another.
    const QList<std::pair<QString, QColor>> names = {
        {QStringLiteral("@window"), colors.window},
        {QStringLiteral("@sheet"), colors.sheet},
        {QStringLiteral("@card"), colors.card},
        {QStringLiteral("@border"), colors.border},
        {QStringLiteral("@textSecondary"), colors.textSecondary},
        {QStringLiteral("@textDisabled"), colors.textDisabled},
        {QStringLiteral("@text"), colors.text},
        {QStringLiteral("@error"), colors.error},
        {QStringLiteral("@fieldHover"), colors.function.hover},
        {QStringLiteral("@field"), colors.number.normal},
        {QStringLiteral("@subtleHover"), colors.subtle.hover},
        {QStringLiteral("@accentText"), colors.accentText},
        {QStringLiteral("@accentOnWindow"), colors.accentOnWindow},
        {QStringLiteral("@accent"), colors.accent.normal},
    };
    for (const auto& [name, color] : names)
    {
        style.replace(name, color.name());
    }
    style.replace(QStringLiteral("@chevron"), colors.dark == true ? QStringLiteral(":/assets/chevron-down-light.svg")
                                                                  : QStringLiteral(":/assets/chevron-down.svg"));
    return style;
}
} // namespace

ThemeManager& ThemeManager::instance()
{
    static ThemeManager manager;
    return manager;
}

// static
ThemeColors ThemeManager::makeColors(const bool dark, const QColor& accent)
{
    ThemeColors colors = dark == true ? darkColors() : lightColors();
    QColor base = accent;
    if (base.isValid() == false)
    {
        base = dark == true ? DARK_MONOCHROME_ACCENT : LIGHT_MONOCHROME_ACCENT;
    }
    colors.accent = {base, mixed(base, colors.window, ACCENT_HOVER_SHARE),
                     mixed(base, colors.window, ACCENT_PRESSED_SHARE)};
    colors.accentText = AppearanceParsing::textColorOn(base);
    colors.accentOnWindow = base;
    if (dark == true && base.lightnessF() < DARK_THEME_MIN_LIGHTNESS)
    {
        colors.accentOnWindow = withLightness(base, DARK_THEME_MIN_LIGHTNESS);
    }
    else if (dark == false && base.lightnessF() > LIGHT_THEME_MAX_LIGHTNESS)
    {
        colors.accentOnWindow = withLightness(base, LIGHT_THEME_MAX_LIGHTNESS);
    }
    return colors;
}

void ThemeManager::start()
{
    connect(&DesktopAppearance::instance(), &DesktopAppearance::changed, this, &ThemeManager::apply);
    connect(&AppConfig::instance(), &AppConfig::changed, this, &ThemeManager::apply);
    connect(QGuiApplication::styleHints(), &QStyleHints::colorSchemeChanged, this, &ThemeManager::apply);
    apply();
}

void ThemeManager::apply()
{
    bool dark = false;
    switch (AppConfig::instance().theme())
    {
        case AppConfig::Theme::Dark:
            dark = true;
            break;

        case AppConfig::Theme::Light:
            break;

        default:
            // Qt's own answer is for the desktops without a portal.
            dark = DesktopAppearance::instance().prefersDark().value_or(
                QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark);
            break;
    }

    const ThemeColors colors = makeColors(dark, DesktopAppearance::instance().accentColor().value_or(QColor()));
    const bool same = m_colors.window == colors.window && m_colors.accent.normal == colors.accent.normal;
    if (same == true) return;
    m_colors = colors;
    DBG_THEME(QStringLiteral("Theme: %1, accent color: %2")
                  .arg(dark == true ? QStringLiteral("dark") : QStringLiteral("light"), colors.accent.normal.name()));
    QApplication::setPalette(paletteFor(colors));
    qApp->setStyleSheet(styleSheetFor(colors));
    emit changed();
}
