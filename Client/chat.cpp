#include "chat.h"
#include "client.h"
#include "ui_chat.h"

Chat::Chat(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::Chat)
{
    ui->setupUi(this);
}

Chat::~Chat()
{
    delete ui;
}

void Chat::updateShow_TE(QString strChatMsg)
{
    ui->show_TE->append(strChatMsg);
}

void Chat::on_send_PB_clicked()
{

    QString strMsg = ui->input_LE->text();
    if(strMsg.isEmpty()){
        return;
    }
    ui->input_LE->clear();
    QString strCurName = Client::getInstance().m_strLoginName;
    // UTF-8 字节数作为柔性数组长度，接收端按 uiMsgLen 用 fromUtf8 解码，中文不再乱码
    QByteArray msgBytes = strMsg.toUtf8();
    QByteArray curBytes = strCurName.toUtf8().left(31);
    QByteArray tarBytes = m_strChatName.toUtf8().left(31);
    PDU* pdu = initPDU(msgBytes.size());
    pdu->uiType = ENUM_TYPE_CHAT_REQ;
    memcpy(pdu->caData,curBytes.constData(),curBytes.size());
    memcpy(pdu->caData+32,tarBytes.constData(),tarBytes.size());
    memcpy(pdu->caMsg,msgBytes.constData(),msgBytes.size());
    Client::getInstance().sendMsg(pdu);
}

