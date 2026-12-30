#pragma once

#include <QList>
#include <QMap>
#include <QObject>
#include <QSize>
#include <QString>

#include <optional>

#include "math/number.h"

// ---------------------------------------------------------------------------
// AppConfig - persists app-level preferences to
//   ~/.config/QtCalc/app.json
// ---------------------------------------------------------------------------
class AppConfig : public QObject
{
    Q_OBJECT

public:
    enum class Theme { System, Dark, Light };

    // One of the keys C1 to C6: a number the user stored, with a name of
    // their choice. No value for a key that is still empty.
    struct ConstantKey
    {
        QString name;
        std::optional<Number> value;
    };
    static constexpr int CONSTANT_KEY_COUNT = 6;

    // decimals() for "as many as the result has".
    static constexpr int DECIMALS_AUTO = -1;
    static constexpr int DECIMALS_MAX  = 15;

    static AppConfig& instance();

    // Directory holding app.json. QStandardPaths::GenericConfigLocation
    // resolves to:
    //   - Native install : ~/.config/QtCalc/
    //   - Flatpak sandbox: ~/.var/app/io.github.wheat32.QtCalc/config/QtCalc/
    static QString configDir();

    [[nodiscard]] Theme theme() const { return m_theme; }
    // The language of the app's texts, as in Localization::Language::code. Empty
    // before the first start, when Localization picks one.
    [[nodiscard]] QString language() const { return m_language; }
    // The mode the app was last in, an AppMode::id().
    [[nodiscard]] QString mode() const { return m_mode; }
    [[nodiscard]] AngleUnit angleUnit() const { return m_angleUnit; }
    // The angle unit of the Graphing mode, which starts out with radians.
    [[nodiscard]] AngleUnit graphAngleUnit() const { return m_graphAngleUnit; }
    // Whether the numbers of a graph's axes are in front of its lines.
    [[nodiscard]] bool graphNumbersOnTop() const { return m_graphNumbersOnTop; }
    // Whether a graph's zeros, intersections, highest and lowest points are marked.
    [[nodiscard]] bool graphKeyPoints() const { return m_graphKeyPoints; }
    // Decimal places results are rounded to when shown.
    [[nodiscard]] int decimals() const { return m_decimals; }
    [[nodiscard]] bool showConstantKeys() const { return m_showConstantKeys; }
    [[nodiscard]] ConstantKey constantKey(int index) const { return m_constantKeys.value(index); }
    [[nodiscard]] bool resultInTitle() const { return m_resultInTitle; }
    // The button in the window's header that keeps the window on top.
    [[nodiscard]] bool showPinButton() const { return m_showPinButton; }
    [[nodiscard]] bool keepHistory() const { return m_keepHistory; }
    [[nodiscard]] bool checkForUpdates() const { return m_checkForUpdates; }
    // Empty until the window was closed for the first time.
    [[nodiscard]] QSize windowSize() const { return m_windowSize; }
    // The units last chosen in a converter, as UnitConversion::Unit ids; empty
    // when there are none. Keyed by the converter's AppMode::id().
    struct UnitPair
    {
        QString from;
        QString to;
    };
    [[nodiscard]] UnitPair converterUnits(const QString& converter) const { return m_converterUnits.value(converter); }

    void setTheme(Theme value);
    void setLanguage(const QString& value);
    void setMode(const QString& value);
    void setAngleUnit(AngleUnit value);
    void setGraphAngleUnit(AngleUnit value);
    void setGraphNumbersOnTop(bool value);
    void setGraphKeyPoints(bool value);
    // Anything outside 0 to DECIMALS_MAX is DECIMALS_AUTO.
    void setDecimals(int value);
    void setShowConstantKeys(bool value);
    void setConstantKey(int index, const ConstantKey& value);
    void setResultInTitle(bool value);
    void setShowPinButton(bool value);
    void setKeepHistory(bool value);
    void setCheckForUpdates(bool value);
    void setWindowSize(const QSize& value);
    void setConverterUnits(const QString& converter, const UnitPair& value);

    // Reads the file again; settings it lacks get their defaults.
    void load();
    // Prints every setting, for the start of the app.
    void logLoadedConfig() const;

signals:
    // A setting changed that the pages show or follow.
    void changed();

private:
    AppConfig();

    void save() const;
    // `key` and `text` are how the log names the setting and its new value.
    template <typename T>
    void update(T& member, const T& value, const QString& key, const QString& text);

    Theme m_theme = Theme::System;
    QString m_language;
    QString m_mode;
    AngleUnit m_angleUnit = AngleUnit::Degrees;
    AngleUnit m_graphAngleUnit = AngleUnit::Radians;
    bool m_graphNumbersOnTop = false;
    bool m_graphKeyPoints = true;
    int m_decimals = DECIMALS_AUTO;
    bool m_showConstantKeys = false;
    QList<ConstantKey> m_constantKeys;
    bool m_resultInTitle = false;
    bool m_showPinButton = true;
    bool m_keepHistory = true;
    bool m_checkForUpdates = true;
    QSize m_windowSize;
    QMap<QString, UnitPair> m_converterUnits;
};
