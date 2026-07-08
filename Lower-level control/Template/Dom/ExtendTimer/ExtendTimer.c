#include "ExtendTimer.h"

static volatile uint32_t __ExtendTimerTicks = 0;
static ExtendTimer_TaskTypedef* ExtendTimer_TaskHead = NULL;

void ExtendTimer_Ticks(void)
{
    __ExtendTimerTicks += TICK_N_MS;
}

uint32_t ExtendTimer_GetTicks(void)
{
    return __ExtendTimerTicks;
}

void ExtendTimer_FlagStart(ExtendTimer_FlagTypedef* ExtendTimerFlag,uint32_t interval_time)
{
    ExtendTimerFlag->last_access_time = __ExtendTimerTicks;
    ExtendTimerFlag->interval_time = interval_time;
    ExtendTimerFlag->sw = true;
}

bool ExtendTimer_GetFlag(ExtendTimer_FlagTypedef* ExtendTimerFlag)
{
    if(ExtendTimerFlag->sw == false)return false;
    if(__ExtendTimerTicks - ExtendTimerFlag->last_access_time >= ExtendTimerFlag->interval_time)
    {
        ExtendTimerFlag->last_access_time = __ExtendTimerTicks;
        return true;
    }
    return false;
}

void ExtendTimer_FlagStop(ExtendTimer_FlagTypedef* ExtendTimerFlag)
{
    ExtendTimerFlag->sw = false;
}

void ExtendTimer_SetTask(ExtendTimer_TaskTypedef* ExtendTimerTask,uint32_t timer,void (*Func)(void* arg),void* arg)
{
    ExtendTimerTask->interval_time = timer;
    ExtendTimerTask->last_access_time = __ExtendTimerTicks;
    ExtendTimerTask->Func = Func;
    ExtendTimerTask->arg = arg;
    ExtendTimerTask->next = NULL;
}

int8_t ExtendTimer_TaskStart(ExtendTimer_TaskTypedef* ExtendTimerTask)
{
    ExtendTimer_TaskTypedef* Task = ExtendTimer_TaskHead;

    ExtendTimerTask->next = NULL;

    if(Task == NULL)
    {
        ExtendTimer_TaskHead = ExtendTimerTask;
        return 0;
    }
    if(Task == ExtendTimerTask)
    {
        return -1;
    }

    while(Task->next != NULL)
    {
        if(Task->next == ExtendTimerTask)
        {
            return -1;
        }
        Task = Task->next;
    }

    Task->next = ExtendTimerTask;
    return 0;
}

int8_t ExtendTimer_TaskStop(ExtendTimer_TaskTypedef* ExtendTimerTask)
{
    ExtendTimer_TaskTypedef* Task = ExtendTimer_TaskHead;

    if(Task == NULL)
    {
        return -1;
    }
    if(Task == ExtendTimerTask)
    {
        ExtendTimer_TaskHead = ExtendTimerTask->next;
        return 0;
    }

    while(Task->next != NULL)
    {
        if(Task->next == ExtendTimerTask)
        {
            Task->next = ExtendTimerTask->next;
            return 0;
        }
        Task = Task->next;
    }

    return -1;
}

void ExtendTimer_TaskLoop(void)
{
    ExtendTimer_TaskTypedef* Task = ExtendTimer_TaskHead;

    while(Task != NULL)
    {
        if(__ExtendTimerTicks - Task->last_access_time >= Task->interval_time)
        {
            Task->last_access_time = __ExtendTimerTicks;
            if(Task->Func != NULL)
            {
                Task->Func(Task->arg);
            }
        }
        Task = Task->next;
    }
}
