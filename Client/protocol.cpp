#include "protocol.h"
#include "pdepool.h"
#include "string.h"

PDU *initPDU(uint uiMsgLen)
{
    //总长度=结构体的大小+柔性数组的长度
    uint uiTotalLen = sizeof(PDU) + uiMsgLen;
    //从内存池取块（池内部按 64 字节对齐分档复用）
    PDU* pdu = (PDU*)PduPool::instance().alloc(uiTotalLen);
    //池里取出的块可能是脏数据，必须清零
    memset(pdu,0,uiTotalLen);

    pdu->uiTotalLen = uiTotalLen;
    pdu->uiMsgLen = uiMsgLen;
    return pdu;
}

void freePDU(PDU* pdu)
{
    if(!pdu) return;
    PduPool::instance().release(pdu,pdu->uiTotalLen);
}
