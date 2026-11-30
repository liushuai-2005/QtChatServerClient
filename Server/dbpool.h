#ifndef DBPOOL_H
#define DBPOOL_H

#include <QSqlDatabase>
#include <QSqlError>
#include <QDebug>
#include <QMutex>
#include <QMutexLocker>
#include <QMap>
#include <QString>
#include <QThread>

// 数据库连接池：Qt 规定一个 QSqlDatabase 连接只能在创建它的线程里使用。
// 本类按"线程"提供独立命名连接，解决线程池多线程共用一个连接的问题。
class DbPool
{
public:
    static DbPool &instance()
    {
        static DbPool pool;
        return pool;
    }

    void init(const QString &host, int port, const QString &user,
              const QString &pwd, const QString &dbName)
    {
        QMutexLocker locker(&m_mutex);
        m_host = host; m_port = port;
        m_user = user; m_pwd = pwd; m_dbName = dbName;
        m_inited = true;
    }

    // 取当前线程专属的连接（按需创建并打开）
    QSqlDatabase connection()
    {
        const QString key = QString::number(
                    reinterpret_cast<quintptr>(QThread::currentThreadId()));
        QMutexLocker locker(&m_mutex);
        if (m_connections.contains(key)) {
            return m_connections.value(key);
        }
        if (!m_inited) {
            return QSqlDatabase();
        }
        QSqlDatabase db = QSqlDatabase::addDatabase("QMYSQL", key);
        db.setHostName(m_host);
        db.setPort(m_port);
        db.setUserName(m_user);
        db.setPassword(m_pwd);
        db.setDatabaseName(m_dbName);
        if (!db.open()) {
            qWarning() << "连接池: 线程" << key << "连接失败" << db.lastError().text();
        }
        m_connections.insert(key, db);
        return db;
    }

private:
    DbPool() : m_port(3306), m_inited(false) {}
    DbPool(const DbPool&) = delete;
    DbPool& operator=(const DbPool&) = delete;

    QMutex m_mutex;
    QMap<QString, QSqlDatabase> m_connections;
    QString m_host, m_user, m_pwd, m_dbName;
    int m_port;
    bool m_inited;
};

#endif // DBPOOL_H
