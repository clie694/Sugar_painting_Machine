#ifndef __EXTENDTIMER_H__
#define __EXTENDTIMER_H__

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>

#define TICK_N_MS (1)

// 扩展时钟标志位结构体
// 注意：扩展时钟结构体创建的变量应该是全局变量或者静态变量，禁止使用局部变量。
typedef struct EXTENDTIMERFLAG_T
{
    uint32_t last_access_time;
    uint32_t interval_time;
    bool sw;
}ExtendTimer_FlagTypedef;

// 扩展时钟任务结构体
typedef struct EXTENDTIMERTASK_T
{
    uint32_t last_access_time;       // 上一次访问时间
    uint32_t interval_time;          // 间隔时间
    void (*Func)(void* arg);         // 任务函数
    void* arg;
    struct EXTENDTIMERTASK_T* next;  // 下一个结构体的地址
}ExtendTimer_TaskTypedef;

void ExtendTimer_Ticks(void);
uint32_t ExtendTimer_GetTicks(void);

void ExtendTimer_FlagStart(ExtendTimer_FlagTypedef* ExtendTimerFlag,uint32_t interval_time);
bool ExtendTimer_GetFlag(ExtendTimer_FlagTypedef* ExtendTimerFlag);
void ExtendTimer_FlagStop(ExtendTimer_FlagTypedef* ExtendTimerFlag);

void ExtendTimer_SetTask(ExtendTimer_TaskTypedef* ExtendTimerTask,uint32_t timer,void (*Func)(void* arg),void* arg);
int8_t ExtendTimer_TaskStart(ExtendTimer_TaskTypedef* ExtendTimerTask);
int8_t ExtendTimer_TaskStop(ExtendTimer_TaskTypedef* ExtendTimerTask);
void ExtendTimer_TaskLoop(void);

#endif /*__EXTENDTIMER_H__*/
