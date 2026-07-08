#ifndef __PLANNER_H__
#define __PLANNER_H__

#include "Motor.h"
#include "Stopper.h"
#include "MathLib.h"
#include "Configuration.h"

#include <stdbool.h>

typedef enum
{
    Axis_X = 0,
    Axis_Y,
    Axis_Z,
    Axis_E
}Axis;

typedef struct PLANNERBLOCK_T
{
    /*补差*/
    unsigned long Step[AXIS_NUM];       // 步数(step)
    int8_t Dir[AXIS_NUM];               // 运动方向(+/-)
    unsigned long BaseStep;             // 补插基准步数(step)

    /*名义速度*/
    double Distance;                    // 实际运动距离(mm)
    double NominalSpeed;                // 名义速度(v)
    unsigned long NominalSpeed_st;      // 名义步进速度(v_st)

    /*加速度*/
    double Acceleration;                // 加速度(mm/s2)
    long Acceleration_st;               // 步进加速度(st/s2)
    long Acceleration_TIM;              // 定时器格式加速度

    /*初速度、末速度*/
    double MaxEntrySpeed;               // 最大进入速度(mm/s)
    double MinEntrySpeed;               // 最小进入速度(mm/s)
    double EntrySpeed;                  // 进入速度(mm/s)
    double SafeSpeed;                   // 安全速度(mm/s)

    /*梯形曲线*/
    long AccelerationUntilStep;         // 结束加速步数
    long DecelerationAfterStep;         // 开始减速步数
    long InitialSpeed_st;               // 初步进速度
    long FinalSpeed_st;                 // 末步进速度

    /*状态*/
    bool Busy;                          // 是否被中断读取
    bool NominalLengthFlag;             // 运动段长度标志位
    bool RecalculateFlag;               // 重新规划标志位

#if ADVANCE
    double AdvanceVolume_st;            // 预挤出步进量(st^3)
    long InitialAdvanceVolume_st;       // 初始预挤出步进量(st^3)
    long FinalAdvanceVolume_st;         // 结束预挤出步进量(st^3)
    long AdvanceSpeed_st;               // 预挤出运动步进速度(st/s)
#endif
}PlannerBlockTypedef;

typedef struct PLANNER_T
{
    /*运动块*/
    PlannerBlockTypedef Block[PLANNER_BLOCK_BUFFER_SIZE];  // 运动块
    uint8_t BlockBufferHead;                               // 写索引
    uint8_t BlockBufferTail;                               // 读索引
    uint8_t BlockBufferNoBusyIndex;                        // 非繁忙运动块索引

    /*补差*/
    long TargetStep[AXIS_NUM];                             // 目标步数(step)
    long CurrentStep[AXIS_NUM];                            // 当前步数(step)
    double StepPerMM[AXIS_NUM];                            // 每mm步数
    uint32_t ExtrudeMultiply;                              // 挤出机倍率

    /*速度*/
    double SpeedAxis[AXIS_NUM];                            // 轴速度(mm/s)
    double LastSpeedAxis[AXIS_NUM];                        // 上一个运动块轴速度(mm/s)
    double LastNominalSpeed;                               // 上一个运动块的名义速度(mm/s)

    /*加速度*/
    double AccelerationAxis_st[AXIS_NUM];                  // 轴步进加速度(st/s2)
}PlannerTypedef;

/*初始化*/
void Planner_Init(PlannerTypedef* Planner);
/*运动块缓冲区相关函数*/
uint8_t Planner_GetNextBufferIndex(uint8_t BufferIndex);
uint8_t Planner_GetPrevBufferIndex(uint8_t BufferIndex);
uint8_t Planner_GetBufferNum(PlannerTypedef* Planner);
void Planner_MoveBufferTail(PlannerTypedef* Planner);
void Planner_ClearBuffer(PlannerTypedef* Planner);
PlannerBlockTypedef* Planner_GetTailBlock(PlannerTypedef* Planner);
uint8_t Planner_GetBlockBufferNoBusyIndex(PlannerTypedef* Planner);

/*功能函数*/
void Planner_SetCurPosition(PlannerTypedef* Planner,double Position_X,double Position_Y,double Position_Z,double Position_E);
void Planner_SetSingleAxisCurPosition(PlannerTypedef* Planner,Axis SingleAxis,double Position_SingleAxis);
/*直线补差函数*/
void Planner_BufferLine(PlannerTypedef* Planner,const double* X,const double* Y,const double* Z,const double* E,double FeedRate);
/*画圆补差函数*/
void Planner_DrawArc(PlannerTypedef* Planner,double* Position, double* target, double *Offset,uint8_t Axis0, uint8_t Axis1, uint8_t AxisLinear,uint8_t AxisExturder, double FeedRate, double Radius, bool IsClockWise);

extern PlannerTypedef Planner;

#endif /*__PLANNER_H__*/
