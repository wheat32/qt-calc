#pragma once

#include <QColor>
#include <QObject>

// ---------------------------------------------------------------------------
// ThemeManager - the app's colors: light or dark as the user or the desktop
// says, with the desktop's accent color when it has one. Applies them to the
// QApplication (palette and stylesheet) and hands them to the widgets that
// paint themselves, which repaint on changed().
// ---------------------------------------------------------------------------

// A button's background in its three states.
struct ButtonColors
{
    QColor normal;
    QColor hover;
    QColor pressed;
};

struct ThemeColors
{
    bool dark = false;

    QColor window;
    QColor sheet;  // the navigation menu, flyouts and other things on top
    QColor card;   // the groups of the settings
    QColor border; // around sheets, cards and buttons
    QColor text;
    QColor textSecondary;
    QColor textDisabled;
    QColor error;

    ButtonColors number;   // the digits
    ButtonColors function; // the operators and functions
    ButtonColors subtle;   // buttons without a background of their own
    ButtonColors accent;   // the equals key and what is switched on
    QColor accentText;     // text on the accent color
    QColor accentOnWindow; // the accent color, legible on the window's background
};

class ThemeManager : public QObject
{
    Q_OBJECT

public:
    static ThemeManager& instance();

    // Applies the theme, and again whenever the setting or the desktop's
    // appearance changes. Call once, after DesktopAppearance::start().
    void start();

    [[nodiscard]] const ThemeColors& colors() const { return m_colors; }

    // The colors for a combination, without applying them. An invalid
    // `accent` gives the monochrome theme.
    [[nodiscard]] static ThemeColors makeColors(bool dark, const QColor& accent);

signals:
    void changed();

private:
    ThemeManager() = default;

    void apply();

    ThemeColors m_colors;
};
