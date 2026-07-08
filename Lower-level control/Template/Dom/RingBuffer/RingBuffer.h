#ifndef __RINGBUFFER_H__
#define __RINGBUFFER_H__

#include <stdio.h>
#include <stdint.h>

#define RINGBUFFER_SIZE (128)

/*
执行逻辑：
    写索引的下一个位置是读索引，则缓冲区为满；
    写索引和读索引一致，则缓冲区为空。
*/
typedef struct RINGBUFFER_T
{
    uint8_t ringbuffer[RINGBUFFER_SIZE]; // 缓冲区
    uint16_t head;                       // 写索引
    uint16_t tail;                       // 读索引
    uint16_t AvailableNumber;            // 数据个数
}RingBufferTypedef;

void RingBuffer_Init(RingBufferTypedef* RingBuffer);
void RingBuffer_StoreChar(RingBufferTypedef* RingBuffer,uint8_t ch);
int16_t RingBuffer_PeekChar(RingBufferTypedef* RingBuffer);
int16_t RingBuffer_ReadChar(RingBufferTypedef* RingBuffer);
void RingBuffer_FlushBuffer(RingBufferTypedef* RingBuffer);
uint16_t RingBuffer_AvailableNumber(RingBufferTypedef* RingBuffer);

#endif /*__RINGBUFFER_H__*/
