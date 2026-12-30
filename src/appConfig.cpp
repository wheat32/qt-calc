#include "appConfig.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>

#include "jsonFile.h"

namespace
{
const QString KEY_THEME              = QStringLiteral("theme");
const QString KEY_LANGUAGE           = QStringLiteral("language");
const QString KEY_MODE               = QStringLiteral("mode");
const QString KEY_ANGLE_UNIT         = QStringLiteral("angle_unit");
const QString KEY_GRAPH_ANGLE_UNIT   = QStringLiteral("graph_angle_unit");
const QString KEY_DECIMALS           = QStringLiteral("decimals");
const QString KEY_SHOW_CONSTANT_KEYS = QStringLiteral("show_constant_keys");
const QString KEY_CONSTANT_KEYS      = QStringLiteral("constant_keys");
const QString KEY_NAME               = QStringLiteral("name");
const QString KEY_VALUE              = QStringLiteral("value");
const QString KEY_RESULT_IN_TITLE    = QStringLiteral("result_in_title");
const QString KEY_KEEP_HISTORY       = QStringLiteral("keep_history");
const QString KEY_CHECK_FOR_UPDATES  = QStringLiteral("check_for_updates");
const QString KEY_WINDOW_WIDTH       = QStringLiteral("window_width");
const QString KEY_WINDOW_HEIGHT      = QStringLiteral("window_height");
const QString KEY_CONVERTER_UNITS    = QStringLiteral("converter_units");
const QString KEY_FROM               = QStringLiteral("from");
const QString KEY_TO                 = QStringLiteral("to");

QString configFile() { return AppConfig::configDir() + QStringLiteral("/app.json"); }

QString themeName(const AppConfig::Theme theme)
{
    switch (theme)
    {
        case AppConfig::Theme::Dark:
            return QStringLiteral("dark");

        case AppConfig::Theme::Light:
            return QStringLiteral("light");

        default:
            return QStringLiteral("system");
    }
}

AppConfig::Theme themeFromName(const QString& name)
{
    for (const AppConfig::Theme theme : {AppConfig::Theme::Dark, AppConfig::Theme::Light})
    {
        if (name == themeName(theme))
        {
            return theme;
        }
    }
    return AppConfig::Theme::System;
}

QString angleUnitName(const AngleUnit unit)
{
    switch (unit)
    {
        case AngleUnit::Radians:
            return QStringLiteral("radians");

        case AngleUnit::Gradians:
            return QStringLiteral("gradians");

        default:
            return QStringLiteral("degrees");
    }
}

AngleUnit angleUnitFromName(const QString& name, const AngleUnit fallback)
{
    for (const AngleUnit unit : {AngleUnit::Degrees, AngleUnit::Radians, AngleUnit::Gradians})
    {
        if (name == angleUnitName(unit))
        {
            return unit;
        }
    }
    return fallback;
}

bool isSame(const AppConfig::ConstantKey& a, const AppConfig::ConstantKey& b)
{
    return a.name == b.name && a.value == b.value;
}
} // namespace

AppConfig& AppConfig::instance()
{
    static AppConfig config;
    return config;
}

AppConfig::AppConfig()
{
    load();
}

// static
QString AppConfig::configDir()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/QtCalc");
}

void AppConfig::load()
{
    QJsonObject root;
    QFile file(configFile());
    if (file.open(QIODevice::ReadOnly) == true)
    {
        root = QJsonDocument::fromJson(file.readAll()).object();
    }

    m_theme = themeFromName(root.value(KEY_THEME).toString());
    m_language = root.value(KEY_LANGUAGE).toString();
    m_mode = root.value(KEY_MODE).toString();
    m_angleUnit = angleUnitFromName(root.value(KEY_ANGLE_UNIT).toString(), AngleUnit::Degrees);
    m_graphAngleUnit = angleUnitFromName(root.value(KEY_GRAPH_ANGLE_UNIT).toString(), AngleUnit::Radians);
    const int decimals = root.value(KEY_DECIMALS).toInt(DECIMALS_AUTO);
    m_decimals = decimals >= 0 && decimals <= DECIMALS_MAX ? decimals : DECIMALS_AUTO;
    m_showConstantKeys = root.value(KEY_SHOW_CONSTANT_KEYS).toBool(false);
    m_resultInTitle = root.value(KEY_RESULT_IN_TITLE).toBool(false);
    m_keepHistory = root.value(KEY_KEEP_HISTORY).toBool(true);
    m_checkForUpdates = root.value(KEY_CHECK_FOR_UPDATES).toBool(true);
    m_windowSize = QSize(root.value(KEY_WINDOW_WIDTH).toInt(), root.value(KEY_WINDOW_HEIGHT).toInt());

    m_constantKeys = QList<ConstantKey>(CONSTANT_KEY_COUNT);
    const QJsonArray keys = root.value(KEY_CONSTANT_KEYS).toArray();
    for (qsizetype i = 0; i < qMin(keys.size(), m_constantKeys.size()); ++i)
    {
        const QJsonObject key = keys.at(i).toObject();
        m_constantKeys[i].name = key.value(KEY_NAME).toString();
        m_constantKeys[i].value = Number::fromString(key.value(KEY_VALUE).toString());
    }

    m_converterUnits.clear();
    const QJsonObject converters = root.value(KEY_CONVERTER_UNITS).toObject();
    for (const QString& converter : converters.keys())
    {
        const QJsonObject pair = converters.value(converter).toObject();
        m_converterUnits.insert(converter, {pair.value(KEY_FROM).toString(), pair.value(KEY_TO).toString()});
    }
}

void AppConfig::save() const
{
    QJsonObject root;
    root.insert(KEY_THEME, themeName(m_theme));
    root.insert(KEY_LANGUAGE, m_language);
    root.insert(KEY_MODE, m_mode);
    root.insert(KEY_ANGLE_UNIT, angleUnitName(m_angleUnit));
    root.insert(KEY_GRAPH_ANGLE_UNIT, angleUnitName(m_graphAngleUnit));
    root.insert(KEY_DECIMALS, m_decimals);
    root.insert(KEY_SHOW_CONSTANT_KEYS, m_showConstantKeys);
    root.insert(KEY_RESULT_IN_TITLE, m_resultInTitle);
    root.insert(KEY_KEEP_HISTORY, m_keepHistory);
    root.insert(KEY_CHECK_FOR_UPDATES, m_checkForUpdates);
    root.insert(KEY_WINDOW_WIDTH, m_windowSize.width());
    root.insert(KEY_WINDOW_HEIGHT, m_windowSize.height());

    QJsonArray keys;
    for (const ConstantKey& constant : m_constantKeys)
    {
        QJsonObject key;
        key.insert(KEY_NAME, constant.name);
        key.insert(KEY_VALUE, constant.value.has_value() == true ? constant.value->toStorageString() : QString());
        keys.append(key);
    }
    root.insert(KEY_CONSTANT_KEYS, keys);

    QJsonObject converters;
    for (auto it = m_converterUnits.constBegin(); it != m_converterUnits.constEnd(); ++it)
    {
        QJsonObject pair;
        pair.insert(KEY_FROM, it.value().from);
        pair.insert(KEY_TO, it.value().to);
        converters.insert(it.key(), pair);
    }
    root.insert(KEY_CONVERTER_UNITS, converters);
    JsonFile::write(configFile(), QJsonDocument(root));
}

template <typename T>
void AppConfig::update(T& member, const T& value)
{
    if (member == value) return;
    member = value;
    save();
    emit changed();
}

void AppConfig::setTheme(const Theme value)
{
    update(m_theme, value);
}

void AppConfig::setLanguage(const QString& value)
{
    update(m_language, value);
}

void AppConfig::setMode(const QString& value)
{
    if (m_mode == value) return;
    m_mode = value;
    save();
}

void AppConfig::setAngleUnit(const AngleUnit value)
{
    update(m_angleUnit, value);
}

void AppConfig::setGraphAngleUnit(const AngleUnit value)
{
    update(m_graphAngleUnit, value);
}

void AppConfig::setDecimals(const int value)
{
    update(m_decimals, value >= 0 && value <= DECIMALS_MAX ? value : DECIMALS_AUTO);
}

void AppConfig::setShowConstantKeys(const bool value)
{
    update(m_showConstantKeys, value);
}

void AppConfig::setConstantKey(const int index, const ConstantKey& value)
{
    if (index < 0 || index >= m_constantKeys.size() || isSame(m_constantKeys.at(index), value) == true) return;
    m_constantKeys[index] = value;
    save();
    emit changed();
}

void AppConfig::setResultInTitle(const bool value)
{
    update(m_resultInTitle, value);
}

void AppConfig::setKeepHistory(const bool value)
{
    update(m_keepHistory, value);
}

void AppConfig::setCheckForUpdates(const bool value)
{
    update(m_checkForUpdates, value);
}

void AppConfig::setWindowSize(const QSize& value)
{
    if (m_windowSize == value) return;
    m_windowSize = value;
    save();
}

void AppConfig::setConverterUnits(const QString& converter, const UnitPair& value)
{
    const UnitPair current = m_converterUnits.value(converter);
    if (current.from == value.from && current.to == value.to) return;
    m_converterUnits.insert(converter, value);
    save();
}
