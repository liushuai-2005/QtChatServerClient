#include "filehash.h"
#include <QSettings>
#include <QFileInfo>
#include <QMutexLocker>
#include <QDebug>

FileHash &FileHash::instance()
{
    static FileHash obj;
    return obj;
}

void FileHash::load(const QString &rootPath)
{
    QMutexLocker locker(&m_mutex);
    m_indexFile = rootPath + "/.filehash.ini";
    m_hash.clear();
    QSettings settings(m_indexFile, QSettings::IniFormat);
    settings.beginGroup("hashes");
    const QStringList keys = settings.allKeys();
    for (const QString &key : keys) {
        QString path = settings.value(key).toString();
        if (QFileInfo::exists(path)) { // 只载入仍然存在的记录
            m_hash.insert(key, path);
        }
    }
    settings.endGroup();
    qDebug() << "文件哈希索引载入" << m_hash.size() << "条";
}

QString FileHash::find(const QString &md5)
{
    QMutexLocker locker(&m_mutex);
    QString path = m_hash.value(md5);
    if (!path.isEmpty() && QFileInfo::exists(path)) {
        return path;
    }
    return QString();
}

void FileHash::add(const QString &md5, const QString &absPath)
{
    if (md5.isEmpty() || absPath.isEmpty()) return;
    QMutexLocker locker(&m_mutex);
    m_hash.insert(md5, absPath);
}

void FileHash::save()
{
    QMutexLocker locker(&m_mutex);
    if (m_indexFile.isEmpty()) return;
    QSettings settings(m_indexFile, QSettings::IniFormat);
    // 删除整个 hashes 组再重建，确保旧键被清掉
    settings.remove("hashes");
    settings.beginGroup("hashes");
    for (auto it = m_hash.constBegin(); it != m_hash.constEnd(); ++it) {
        settings.setValue(it.key(), it.value());
    }
    settings.endGroup();
    settings.sync();
}
