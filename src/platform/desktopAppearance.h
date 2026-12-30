#pragma once

// desktopAppearance.h
// The desktop's accent color and its light or dark preference.
//
// Read, in order, from whichever source answers first:
//   1. XDG Desktop Portal: org.freedesktop.appearance, which KDE Plasma,
//      GNOME, COSMIC, elementary and others answer. Works natively, in the
//      AppImage and inside the Flatpak sandbox, and updates live.
//   2. Outside the Flatpak sandbox only, the desktop's own setting: KDE's
//      kdeglobals or GNOME's gsettings.
// Without any answer the app stays monochrome.

#include <QColor>
#include <QDBusVariant>
#include <QObject>
#include <QString>

#include <optional>

class DesktopAppearance : public QObject
{
    Q_OBJECT

public:
    static DesktopAppearance& instance();

    // Asks the desktop, waiting a moment for the answer so the first window
    // already has the right colors. Call once, after QApplication exists.
    void start();

    // Nothing when the desktop has no accent color, or none that is known.
    [[nodiscard]] std::optional<QColor> accentColor() const { return m_accent; }
    [[nodiscard]] std::optional<bool> prefersDark() const { return m_dark; }

signals:
    void changed();

private slots:
    void onPortalSettingChanged(const QString& ns, const QString& key, const QDBusVariant& value);

private:
    DesktopAppearance() = default;

    void applyPortalValue(const QString& key, const QVariant& value);
    void readDesktopSettings();

    std::optional<QColor> m_accent;
    std::optional<bool> m_dark;
};
