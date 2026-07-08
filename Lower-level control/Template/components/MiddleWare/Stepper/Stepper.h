#ifndef __STEPPER_H__
#define __STEPPER_H__

#include <stdbool.h>

#include "Planner.h"

typedef struct STEPPER_T
{
    /*当前处理运动块*/
    PlannerBlockTypedef* CurrentBlock;  // 当前运动块，存放读运动块

    /*DDA参数*/
    long Count[AXIS_NUM];               // DDA参数
    long CompletedCount;                // 完成步数计数

    /*轴参数*/
    long PositionCount[AXIS_NUM];       // 轴位置
    int8_t DirectionCount[AXIS_NUM];    // 轴运动方向
    bool IsSendPulse[AXIS_NUM];         // 脉冲发送标志位

    /*相关时间计算*/
    uint8_t StepperLoop;
    uint8_t NominalLoop;
    unsigned long DecelerationTimer;    // 减速CCR
    unsigned long AccelerationTimer;    // 加速CCR
    unsigned long NominalTimer;         // 匀速CCR

#if ADVANCE
    long CurAdvanceVolumeMicroStep;     // 当前累积的预挤出micro step量
    long LastAdvanceVolumeStep;         // 上一次转换后的预挤出量(step)
    long CurAdvanceVolumeStep;          // 当前预挤出量(step)

    bool IsAccelerating;                // 加速段标志位
    bool IsDecelerating;                // 减速段标志位
#endif
}StepperTypedef;

/*初始化函数*/
void Stepper_Init(StepperTypedef* StepperStructure);
/*功能函数*/
void Stepper_SetCurPosition(StepperTypedef* StepperStructure,double Position_X,double Position_Y,double Position_Z,double Position_E);
void Stepper_SetSingleAxisCurPosition(StepperTypedef* StepperStructure,Axis SingleAxis,double Position);
void Stepper_Handler(StepperTypedef* StepperStructure); // 步进中断
void Pulse_Handler(StepperTypedef* StepperStructure);   // 脉冲中断
void Motion_EmergencyShutdown(void);
void Motion_SyncPositionFromStepper(StepperTypedef* StepperStructure);

extern StepperTypedef StepperStructure;

#endif /*__STEPPER_H__*/
