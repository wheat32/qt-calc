#include "historyStore.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>

#include "appConfig.h"
#include "debug.h"
#include "jsonFile.h"

namespace
{
const QString KEY_ENTRIES    = QStringLiteral("entries");
const QString KEY_EXPRESSION = QStringLiteral("expression");
const QString KEY_RESULT     = QStringLiteral("result");
const QString KEY_EQUATIONS  = QStringLiteral("equations");
const QString KEY_TEXT       = QStringLiteral("text");
const QString KEY_PARAMETERS = QStringLiteral("parameters");

QList<HistoryStore::Entry> readEntries(const QJsonArray& saved)
{
    QList<HistoryStore::Entry> entries;
    for (const QJsonValue& value : saved)
    {
        const QJsonObject object = value.toObject();
        const std::optional<Number> result = Number::fromString(object.value(KEY_RESULT).toString());
        const QString expression = object.value(KEY_EXPRESSION).toString();
        if (result.has_value() == false || expression.isEmpty() == true) continue;
        entries.append({expression, *result});
        if (entries.size() == HistoryStore::MAX_ENTRIES) break;
    }
    return entries;
}

QList<HistoryStore::Equation> readEquations(const QJsonArray& saved)
{
    QList<HistoryStore::Equation> equations;
    for (const QJsonValue& value : saved)
    {
        const QJsonObject object = value.toObject();
        HistoryStore::Equation equation;
        equation.text = object.value(KEY_TEXT).toString();
        if (equation.text.isEmpty() == true) continue;
        const QJsonObject parameters = object.value(KEY_PARAMETERS).toObject();
        for (auto it = parameters.constBegin(); it != parameters.constEnd(); ++it)
        {
            if (it.value().isDouble() == false) continue;
            equation.parameters.insert(it.key(), it.value().toDouble());
        }
        equations.append(equation);
        if (equations.size() == HistoryStore::MAX_ENTRIES) break;
    }
    return equations;
}
} // namespace

HistoryStore& HistoryStore::instance()
{
    static HistoryStore store;
    return store;
}

HistoryStore::HistoryStore() : m_persistent(AppConfig::instance().keepHistory())
{
    load();
}

// static
QString HistoryStore::filePath()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
           + QStringLiteral("/QtCalc/history.json");
}

void HistoryStore::load()
{
    if (m_persistent == false)
    {
        DBG_APP(QStringLiteral("History: not kept"));
        return;
    }
    QJsonObject root;
    QFile file(filePath());
    if (file.open(QIODevice::ReadOnly) == true)
    {
        root = QJsonDocument::fromJson(file.readAll()).object();
    }
    m_entries = readEntries(root.value(KEY_ENTRIES).toArray());
    m_equations = readEquations(root.value(KEY_EQUATIONS).toArray());
    DBG_APP(QStringLiteral("History: %1 calculations and %2 equations in %3")
                .arg(m_entries.size()).arg(m_equations.size()).arg(filePath()));
    emit changed();
}

void HistoryStore::add(const QString& expression, const Number& result)
{
    m_entries.prepend({expression, result});
    if (m_entries.size() > MAX_ENTRIES)
    {
        m_entries.removeLast();
    }
    save();
    emit changed();
}

void HistoryStore::remove(const int index)
{
    if (index < 0 || index >= m_entries.size()) return;
    m_entries.removeAt(index);
    save();
    emit changed();
}

void HistoryStore::clear()
{
    m_entries.clear();
    save();
    emit changed();
}

void HistoryStore::addEquation(const Equation& equation)
{
    if (m_equations.isEmpty() == false && m_equations.constFirst() == equation) return;
    m_equations.removeIf([&equation](const Equation& other) { return other.text == equation.text; });
    m_equations.prepend(equation);
    if (m_equations.size() > MAX_ENTRIES)
    {
        m_equations.removeLast();
    }
    save();
    emit changed();
}

void HistoryStore::removeEquation(const int index)
{
    if (index < 0 || index >= m_equations.size()) return;
    m_equations.removeAt(index);
    save();
    emit changed();
}

void HistoryStore::clearEquations()
{
    m_equations.clear();
    save();
    emit changed();
}

void HistoryStore::setPersistent(const bool persistent)
{
    if (m_persistent == persistent) return;
    m_persistent = persistent;
    if (persistent == true)
    {
        save();
        return;
    }
    if (QFile::exists(filePath()) == true && QFile::remove(filePath()) == false)
    {
        DBG_APP(QStringLiteral("Failed to delete ") + filePath());
    }
}

void HistoryStore::save() const
{
    if (m_persistent == false) return;
    QJsonArray saved;
    for (const Entry& entry : m_entries)
    {
        QJsonObject object;
        object.insert(KEY_EXPRESSION, entry.expression);
        object.insert(KEY_RESULT, entry.result.toStorageString());
        saved.append(object);
    }
    QJsonArray equations;
    for (const Equation& equation : m_equations)
    {
        QJsonObject parameters;
        for (auto it = equation.parameters.constBegin(); it != equation.parameters.constEnd(); ++it)
        {
            parameters.insert(it.key(), it.value());
        }
        QJsonObject object;
        object.insert(KEY_TEXT, equation.text);
        object.insert(KEY_PARAMETERS, parameters);
        equations.append(object);
    }
    QJsonObject root;
    root.insert(KEY_ENTRIES, saved);
    root.insert(KEY_EQUATIONS, equations);
    JsonFile::write(filePath(), QJsonDocument(root));
}
