#include "protocol.h"
#include "pdepool.h"
#include "string.h"

PDU *initPDU(uint uiMsgLen)
{
    uint uiTotalLen = sizeof(PDU) + uiMsgLen;
    PDU* pdu = (PDU*)PduPool::instance().alloc(uiTotalLen);
    memset(pdu,0,uiTotalLen);   // 池里取出的块可能是脏数据，必须清零
    pdu->uiTotalLen = uiTotalLen;
    pdu->uiMsgLen = uiMsgLen;
    return pdu;
}

void freePDU(PDU* pdu)
{
    if(!pdu) return;
    PduPool::instance().release(pdu,pdu->uiTotalLen);
}
