#include "RingBuffer.h"

void RingBuffer_Init(RingBufferTypedef* RingBuffer)
{
    RingBuffer->head = 0;
    RingBuffer->tail = 0;
    RingBuffer->AvailableNumber = 0;
}

void RingBuffer_StoreChar(RingBufferTypedef* RingBuffer,uint8_t ch)
{
    uint16_t NextHead = (RingBuffer->head + 1) % RINGBUFFER_SIZE;

    if(NextHead == RingBuffer->tail)
    {
        return;
    }

    RingBuffer->ringbuffer[RingBuffer->head] = ch;
    RingBuffer->head = NextHead;
    RingBuffer->AvailableNumber++;
}

int16_t RingBuffer_PeekChar(RingBufferTypedef* RingBuffer)
{
    if(RingBuffer->head == RingBuffer->tail)
    {
        return -1;
    }

    return RingBuffer->ringbuffer[RingBuffer->tail];
}

int16_t RingBuffer_ReadChar(RingBufferTypedef* RingBuffer)
{
    uint8_t Data = 0;

    if(RingBuffer->head == RingBuffer->tail)
    {
        return -1;
    }

    Data = RingBuffer->ringbuffer[RingBuffer->tail];
    RingBuffer->tail = (RingBuffer->tail + 1) % RINGBUFFER_SIZE;
    if(RingBuffer->AvailableNumber)
    {
        RingBuffer->AvailableNumber--;
    }

    return Data;
}

void RingBuffer_FlushBuffer(RingBufferTypedef* RingBuffer)
{
    RingBuffer->head = 0;
    RingBuffer->tail = 0;
    RingBuffer->AvailableNumber = 0;
}

uint16_t RingBuffer_AvailableNumber(RingBufferTypedef* RingBuffer)
{
    return RingBuffer->AvailableNumber;
}
