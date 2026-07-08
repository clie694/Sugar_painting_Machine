#ifndef __STOPPER_H__
#define __STOPPER_H__

#include "GPIO_Stopper.h"
#include "Configuration.h"

#include <stdbool.h>

typedef enum
{
    Stopper_XMin = 0,
    Stopper_YMin,
    Stopper_ZMin,
    Stopper_XMax,
    Stopper_YMax,
}StopperNumber;

typedef enum
{
    Stopper_Min = 0,
    Stopper_Max
}StopperDir;

typedef enum
{
    Stopper_X = 0,
    Stopper_Y,
    Stopper_Z
}StopperAxis;

typedef struct STOPPER_T
{
    bool CurStopperState[STOPPER_NUM];      // 当前限位器状态，false为释放，true为触发
    bool LastStopperState[STOPPER_NUM];     // 上一次限位器状态
    bool EndStopHit[STOPPER_AXIS];          // hit状态，按X/Y/Z轴记录
    bool EndStopReported[STOPPER_AXIS];
    long TrigStep[STOPPER_AXIS];            // 触发限位时的步数
    double StepPerMM[STOPPER_AXIS];         // 每mm步数
    double MinPosition[STOPPER_AXIS];       // 软件限位最小位置
    double MaxPosition[STOPPER_AXIS];       // 软件限位最大位置

    /*开关*/
    bool SoftwareEndStop[STOPPER_DIR];      // 软件限位开关，Min/Max
    bool HardwareEndStop[STOPPER_DIR];      // 硬件限位开关，Min/Max
    bool PlatformCheck;                     // 平台校验开关，回零校验时使用
}StopperTypedef;

/*限位器结构体初始化函数*/
void Stopper_Init(StopperTypedef* Stopper);
/*限位器状态读取函数*/
bool Stopper_GetXMinState(void);
bool Stopper_GetXMaxState(void);
bool Stopper_GetYMinState(void);
bool Stopper_GetYMaxState(void);
bool Stopper_GetZMinState(void);
/*软件限位函数*/
void Stopper_SoftwareEndStops(StopperTypedef* Stopper,double TargetPosition[3]);
/*状态检查函数*/
void Stopper_Check(StopperTypedef* Stopper);
/*清除hit状态函数*/
void Stopper_ClearEndStopHit(StopperTypedef* Stopper);

extern StopperTypedef Stopper;

#endif /*__STOPPER_H__*/
