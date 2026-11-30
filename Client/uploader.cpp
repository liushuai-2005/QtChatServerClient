#include "protocol.h"
#include "uploader.h"

#include <QFile>
#include <QThread>
#include <QDebug>

Uploader::Uploader(const QString strFilePath, qint64 startOffset, qint64 endOffset)
{
    m_strUploadFilePath = strFilePath;
    m_iStartOffset = startOffset;
    m_iEndOffset = endOffset; // -1 表示到文件末尾
}

void Uploader::start()
{
    QThread* thread = new QThread;
    this->moveToThread(thread);
    connect(thread,&QThread::started,this,&Uploader::uploadFile,Qt::QueuedConnection);
    connect(this,&Uploader::finished,thread,&QThread::quit,Qt::QueuedConnection);
    connect(thread,&QThread::finished,thread,&QThread::deleteLater,Qt::QueuedConnection);
    thread->start();
}

void Uploader::uploadFile()
{
    QFile file(m_strUploadFilePath);
    if(!file.open(QIODevice::ReadOnly)){
        emit errorMsg("打开文件失败");
        emit finished();
        return;
    }
    qint64 pos = m_iStartOffset;
    file.seek(pos);
    const int CHUNK = 4096;
    while (true) {
        if(m_iEndOffset >= 0 && pos >= m_iEndOffset){
            break; // 本分片读完
        }
        int want = CHUNK;
        if(m_iEndOffset >= 0 && pos + want > m_iEndOffset){
            want = static_cast<int>(m_iEndOffset - pos);
        }
        PDU* datapdu = initPDU(want);
        datapdu->uiType = ENUM_TYPE_UPLOAD_FILE_DATA_REQ;
        // caData 前 8 字节携带本分片写入偏移，服务端按此 seek（支持乱序到达）
        memcpy(datapdu->caData, &pos, sizeof(qint64));
        qint64 ret = file.read(datapdu->caMsg, want);
        if(ret <= 0){
            freePDU(datapdu);
            break;
        }
        datapdu->uiMsgLen = static_cast<uint>(ret);
        datapdu->uiTotalLen = sizeof(PDU) + ret;
        emit uploadPDU(datapdu);
        pos += ret;
    }
    file.close();
    emit finished();
}
