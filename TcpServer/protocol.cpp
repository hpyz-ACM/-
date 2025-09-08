#include "protocol.h"

PDU *mkPDU(uint caMsgLen)
{
    uint allPDULen = sizeof(PDU) + caMsgLen; //总长度：消息结构体占用长度+实际消息长度
    PDU *pdu = (PDU*)malloc(allPDULen);  //通过获得的结构体大小进行空间分配
    if(pdu == nullptr) exit(EXIT_FAILURE);
    memset(pdu, 0, allPDULen);
    pdu->allPDULen = allPDULen;
    pdu->caMsgLen = caMsgLen;

    return pdu;

}
