#ifndef SECURE_H
#define SECURE_H

// 密码摘要 / 文件摘要工具（头文件内联，Client 与 Server 各放一份）
#include <QCryptographicHash>
#include <QByteArray>
#include <QString>
#include <QFile>
#include <QGlobalStatic>

#if QT_VERSION >= QT_VERSION_CHECK(5, 10, 0)
#include <QRandomGenerator>
#endif

namespace Secure {

// 生成 bytes 字节随机数，返回十六进制字符串
inline QByteArray randomHex(int bytes = 16)
{
    QByteArray buf(bytes, Qt::Uninitialized);
#if QT_VERSION >= QT_VERSION_CHECK(5, 10, 0)
    for (int i = 0; i < bytes; ++i) {
        buf[i] = static_cast<char>(QRandomGenerator::global()->bounded(256));
    }
#else
    qsrand(static_cast<uint>(QTime::currentTime().msec()));
    for (int i = 0; i < bytes; ++i) {
        buf[i] = static_cast<char>(qrand() % 256);
    }
#endif
    return buf.toHex();
}

// 客户端口令变换：SHA256(pwd) -> 32 字节二进制
inline QByteArray clientPwdHash(const QString &pwd)
{
    return QCryptographicHash::hash(pwd.toUtf8(), QCryptographicHash::Sha256);
}

// 服务端二次变换：SHA256(clientHash + salt) -> 64 位十六进制字符串
inline QByteArray serverPwdHash(const QByteArray &clientHash, const QByteArray &salt)
{
    return QCryptographicHash::hash(clientHash + salt, QCryptographicHash::Sha256).toHex();
}

// 流式计算文件 MD5，避免大文件一次性读入内存
inline QByteArray fileMd5(const QString &path, bool *ok = nullptr)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        if (ok) *ok = false;
        return QByteArray();
    }
    QCryptographicHash h(QCryptographicHash::Md5);
    QByteArray buf;
    buf.resize(64 * 1024);
    qint64 n = 0;
    while ((n = f.read(buf.data(), buf.size())) > 0) {
        h.addData(buf.constData(), static_cast<int>(n));
    }
    f.close();
    if (ok) *ok = true;
    return h.result().toHex();
}

} // namespace Secure

#endif // SECURE_H
