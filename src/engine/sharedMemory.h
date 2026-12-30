#pragma once

// sharedMemory.h
// The memory (MS, MR, M+) that the Standard and Scientific modes share.

#include <QObject>

#include "../math/number.h"
#include "memoryStore.h"

class SharedMemory : public QObject
{
    Q_OBJECT

public:
    static SharedMemory& instance()
    {
        static SharedMemory memory;
        return memory;
    }

    [[nodiscard]] MemoryStore<Number>& store() { return m_store; }

signals:
    void changed();

private:
    SharedMemory()
    {
        m_store.onChanged = [this]()
        {
            emit changed();
        };
    }

    MemoryStore<Number> m_store;
};
