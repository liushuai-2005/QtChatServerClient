#ifndef FILEHASH_H
#define FILEHASH_H

#include <QObject>
#include <QHash>
#include <QMutex>
#include <QString>

// 文件哈希索引：记录 md5 -> 已存在文件的绝对路径，用于秒传。
// 索引持久化到 rootPath/.filehash.ini，重启后仍可秒传。
class FileHash : public QObject
{
public:
    static FileHash &instance();

    void load(const QString &rootPath);
    // 若 md5 已存在且文件仍在，返回源文件路径；否则返回空
    QString find(const QString &md5);
    // 记录新上传完成的文件
    void add(const QString &md5, const QString &absPath);
    // 保存索引到磁盘
    void save();

private:
    FileHash() = default;
    FileHash(const FileHash&) = delete;
    FileHash& operator=(const FileHash&) = delete;

    QMutex m_mutex;
    QHash<QString, QString> m_hash; // md5 -> 绝对路径
    QString m_indexFile;
};

#endif // FILEHASH_H
