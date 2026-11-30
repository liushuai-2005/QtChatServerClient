#ifndef PDUPOOL_H
#define PDUPOOL_H

#include <QMutex>
#include <QMutexLocker>
#include <QMap>
#include <cstdlib>

// PDU 内存池：按"分档大小"缓存已释放的块，避免频繁 malloc/free。
// PDU 的柔性数组长度常见就那么几档（0/64/4096/路径长度），命中率很高。
class PduPool
{
public:
    static PduPool &instance()
    {
        static PduPool pool;
        return pool;
    }

    void *alloc(size_t size)
    {
        size_t slot = align(size);
        {
            QMutexLocker locker(&m_mutex);
            QList<void*> &list = m_free[slot];
            if (!list.isEmpty()) {
                return list.takeLast();
            }
        }
        return malloc(slot);
    }

    void release(void *p, size_t size)
    {
        if (!p) return;
        size_t slot = align(size);
        QMutexLocker locker(&m_mutex);
        QList<void*> &list = m_free[slot];
        // 每档最多缓存 256 块，防止内存无限增长
        if (list.size() < 256) {
            list.append(p);
        } else {
            free(p);
        }
    }

private:
    PduPool() {}
    PduPool(const PduPool&) = delete;
    PduPool& operator=(const PduPool&) = delete;

    // 向上对齐到 64 字节，减少分档数量
    static size_t align(size_t size)
    {
        const size_t unit = 64;
        return ((size + unit - 1) / unit) * unit;
    }

    QMutex m_mutex;
    QMap<size_t, QList<void*> > m_free;
};

#endif // PDUPOOL_H
