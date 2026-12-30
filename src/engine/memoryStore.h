#pragma once

// memoryStore.h
// The numbers stored with MS, newest first. Each engine's kind of number has
// its own store: Number for the calculators, qint64 for the Programmer mode.

#include <QList>

#include <functional>

template <typename Value>
class MemoryStore
{
public:
    static constexpr int MAX_ITEMS = 100;

    [[nodiscard]] bool isEmpty() const { return m_items.isEmpty(); }
    [[nodiscard]] const QList<Value>& items() const { return m_items; }

    void store(const Value& value)
    {
        m_items.prepend(value);
        if (m_items.size() > MAX_ITEMS)
        {
            m_items.removeLast();
        }
        changed();
    }

    // Replaces the item at `index`, M+ and M- with their result. In an empty
    // memory the first item counts as 0, so it is added.
    void replace(const int index, const Value& value)
    {
        if (m_items.isEmpty() == true)
        {
            store(value);
            return;
        }
        if (index < 0 || index >= m_items.size()) return;
        m_items[index] = value;
        changed();
    }

    // The item at `index`, or 0 when the memory is empty.
    [[nodiscard]] Value at(const int index) const { return m_items.value(index, Value()); }

    void remove(const int index)
    {
        if (index < 0 || index >= m_items.size()) return;
        m_items.removeAt(index);
        changed();
    }

    void clear()
    {
        m_items.clear();
        changed();
    }

    // Called after every change.
    std::function<void()> onChanged;

private:
    void changed() const
    {
        if (onChanged != nullptr)
        {
            onChanged();
        }
    }

    QList<Value> m_items;
};
