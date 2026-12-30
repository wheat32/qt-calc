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
    m_entries.clear();
    QFile file(filePath());
    if (file.open(QIODevice::ReadOnly) == true)
    {
        const QJsonArray saved = QJsonDocument::fromJson(file.readAll()).object().value(KEY_ENTRIES).toArray();
        for (const QJsonValue& value : saved)
        {
            const QJsonObject object = value.toObject();
            const std::optional<Number> result = Number::fromString(object.value(KEY_RESULT).toString());
            const QString expression = object.value(KEY_EXPRESSION).toString();
            if (result.has_value() == false || expression.isEmpty() == true) continue;
            m_entries.append({expression, *result});
            if (m_entries.size() == MAX_ENTRIES) break;
        }
    }
    DBG_APP(QStringLiteral("History: %1 calculations in %2").arg(m_entries.size()).arg(filePath()));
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
    QJsonObject root;
    root.insert(KEY_ENTRIES, saved);
    JsonFile::write(filePath(), QJsonDocument(root));
}
