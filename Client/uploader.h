#ifndef UPLOADER_H
#define UPLOADER_H

#include "protocol.h"

#include <QObject>

// 每个 Uploader 实例负责文件的一个分片区间 [startOffset, endOffset)。
// 多线程分片上传：File 会创建 N 个实例，各自在一个 QThread 中读取并发送。
class Uploader : public QObject
{
    Q_OBJECT
public:
    Uploader(const QString strFilePath, qint64 startOffset = 0, qint64 endOffset = -1);
    QString m_strUploadFilePath;
    qint64 m_iStartOffset;   // 本分片起点
    qint64 m_iEndOffset;     // 本分片终点（-1 表示读到文件尾）
    void start();
public slots:
    void uploadFile();

signals:
    void errorMsg(const QString& msg);
    void uploadPDU(PDU* pdu);
    void finished();
};

#endif // UPLOADER_H
