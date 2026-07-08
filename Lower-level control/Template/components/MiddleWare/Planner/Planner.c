#include "Planner.h"

#include "freertos/FreeRTOS.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

PlannerTypedef Planner;

static portMUX_TYPE BSP_PlannerMux = portMUX_INITIALIZER_UNLOCKED;

/**
  * @brief     最大步进加速度初始化，ps：取配置加速度*st/mm
  * @warning   要先完成st/mm的初始化
  * @param     无
  * @retval    无
  */
static void Planner_AceelerationAxis_stInit(PlannerTypedef* Planner)
{
    Planner->AccelerationAxis_st[Axis_X] = MAX_ACCELERATION_X * Planner->StepPerMM[Axis_X];
    Planner->AccelerationAxis_st[Axis_Y] = MAX_ACCELERATION_Y * Planner->StepPerMM[Axis_Y];
    Planner->AccelerationAxis_st[Axis_Z] = MAX_ACCELERATION_Z * Planner->StepPerMM[Axis_Z];
    Planner->AccelerationAxis_st[Axis_E] = MAX_ACCELERATION_E * Planner->StepPerMM[Axis_E];
}

/**
  * @brief     规划器初始化
  * @param     Planner 规划器结构体
  * @retval    无
  */
void Planner_Init(PlannerTypedef* Planner)
{
    uint8_t i = 0;
    double Temp_StepPerMM[] = DEFAULT_STEP_PER_MM;

    Planner->BlockBufferHead = 0;
    Planner->BlockBufferTail = 0;
    Planner->BlockBufferNoBusyIndex = 0;

    for(i = 0;i < AXIS_NUM;i++)
    {
        Planner->StepPerMM[i] = Temp_StepPerMM[i];
        Planner->CurrentStep[i] = 0;
        Planner->TargetStep[i] = 0;
    }
    Planner->ExtrudeMultiply = DEFAULT_EXTRUDE_MULTIPLY;

    for(i = 0;i < AXIS_NUM;i++)
    {
        Planner->SpeedAxis[i] = 0.0;
        Planner->LastSpeedAxis[i] = 0.0;
    }
    Planner->LastNominalSpeed = 0.0;

    Planner_AceelerationAxis_stInit(Planner);
}

/**
  * @brief     获取输入索引的下一个索引
  * @param     BufferIndex 当前索引
  * @retval    下一个索引
  */
uint8_t Planner_GetNextBufferIndex(uint8_t BufferIndex)
{
    BufferIndex++;
    if(BufferIndex == PLANNER_BLOCK_BUFFER_SIZE)
    {
        BufferIndex = 0;
    }
    return BufferIndex;
}

/**
  * @brief     获取输入索引的上一个索引
  * @param     BufferIndex 当前索引
  * @retval    上一个索引
  */
uint8_t Planner_GetPrevBufferIndex(uint8_t BufferIndex)
{
    if(BufferIndex == 0)
    {
        BufferIndex = PLANNER_BLOCK_BUFFER_SIZE;
    }
    BufferIndex--;
    return BufferIndex;
}

/**
  * @brief     获取运动块缓冲区的个数
  * @param     Planner 运动规划器结构体
  * @retval    运动块个数
  */
uint8_t Planner_GetBufferNum(PlannerTypedef* Planner)
{
    return (Planner->BlockBufferHead - Planner->BlockBufferTail + PLANNER_BLOCK_BUFFER_SIZE) & (PLANNER_BLOCK_BUFFER_SIZE - 1);
}

/**
  * @brief     前移运动块缓冲区尾索引
  * @param     Planner 运动规划器结构体
  * @retval    无
  */
void Planner_MoveBufferTail(PlannerTypedef* Planner)
{
    if(Planner->BlockBufferTail != Planner->BlockBufferHead)
    {
        Planner->BlockBufferTail = (Planner->BlockBufferTail + 1) & (PLANNER_BLOCK_BUFFER_SIZE - 1);
    }
}

/**
  * @brief     清空运动块缓冲区
  * @param     Planner 运动规划器结构体
  * @retval    无
  */
void Planner_ClearBuffer(PlannerTypedef* Planner)
{
    portENTER_CRITICAL(&BSP_PlannerMux);
    Planner->BlockBufferTail = Planner->BlockBufferHead;
    Planner->BlockBufferNoBusyIndex = Planner->BlockBufferHead;
    portEXIT_CRITICAL(&BSP_PlannerMux);
}

/**
  * @brief     获取运动块缓冲区尾块
  * @param     Planner 运动规划器结构体
  * @retval    尾块地址
  */
PlannerBlockTypedef* Planner_GetTailBlock(PlannerTypedef* Planner)
{
    PlannerBlockTypedef* Block = &Planner->Block[Planner->BlockBufferTail];

    if(Planner->BlockBufferHead == Planner->BlockBufferTail)
    {
        return NULL;
    }
    return Block;
}

/**
  * @brief     获取非繁忙运动块索引
  * @param     Planner 运动规划器结构体
  * @retval    非繁忙运动块索引
  */
uint8_t Planner_GetBlockBufferNoBusyIndex(PlannerTypedef* Planner)
{
    uint8_t BlockBufferNoBusyIndex = 0;

    portENTER_CRITICAL(&BSP_PlannerMux);
    BlockBufferNoBusyIndex = Planner->BlockBufferNoBusyIndex;
    portEXIT_CRITICAL(&BSP_PlannerMux);

    return BlockBufferNoBusyIndex;
}

/**
  * @brief     计算允许减速的最大初速度
  * @param     Acceleration 加速度
  * @param     TargetSpeed 目标速度
  * @param     Distance 运动距离
  * @retval    允许的初速度
  */
static double Planner_GetAllowableSpeed(double Acceleration,double TargetSpeed,double Distance)
{
    return sqrt(TargetSpeed * TargetSpeed - 2.0 * Acceleration * Distance);
}

/**
  * @brief     计算加速度运动距离
  * @param     InitialSpeed 初速度
  * @param     TargetSpeed 目标速度
  * @param     Acceleration 加速度
  * @retval    加速距离
  */
static double Planner_CalculateAccelerationDistance(double InitialSpeed,double TargetSpeed,double Acceleration)
{
    if(Acceleration != 0)
    {
        return (TargetSpeed * TargetSpeed - InitialSpeed * InitialSpeed) / (2.0 * Acceleration);
    }
    return 0.0;
}

/**
  * @brief     计算交汇点处的加速距离
  * @param     InitialSpeed 初速度
  * @param     TargetSpeed 末速度
  * @param     Acceleration 加速度
  * @param     Distance 运动距离
  * @retval    加速距离
  */
static double Planner_CalculateIntersectionAccelerationDistance(double InitialSpeed,double TargetSpeed,double Acceleration,double Distance)
{
    if(Acceleration != 0)
    {
        return (2.0 * Acceleration * Distance - InitialSpeed * InitialSpeed + TargetSpeed * TargetSpeed) / (4.0 * Acceleration);
    }
    return 0.0;
}

/**
  * @brief     计算距离、名义速度和步进速度
  * @param     Planner 运动规划器结构体
  * @param     Block 当前运动块
  * @param     FeedRate 进给速度
  * @retval    无
  */
static void Planner_CalculateSpeed(PlannerTypedef* Planner,PlannerBlockTypedef* Block,double FeedRate)
{
    double DistanceAxis[AXIS_NUM];
    double InverseDistance = 0.0;
    double InverseSecond = 0.0;
    uint32_t MicroSecond = 0;
    uint8_t BufferNum = 0;
    double SpeedFactor = 1.0;

    DistanceAxis[Axis_X] = (Planner->TargetStep[Axis_X] - Planner->CurrentStep[Axis_X]) / Planner->StepPerMM[Axis_X];
    DistanceAxis[Axis_Y] = (Planner->TargetStep[Axis_Y] - Planner->CurrentStep[Axis_Y]) / Planner->StepPerMM[Axis_Y];
    DistanceAxis[Axis_Z] = (Planner->TargetStep[Axis_Z] - Planner->CurrentStep[Axis_Z]) / Planner->StepPerMM[Axis_Z];
    DistanceAxis[Axis_E] = (Planner->TargetStep[Axis_E] - Planner->CurrentStep[Axis_E]) / Planner->StepPerMM[Axis_E] * Planner->ExtrudeMultiply / 100;

    if((Block->Step[Axis_X] <= DEFAULT_DROP_SEGMENTS) && (Block->Step[Axis_Y] <= DEFAULT_DROP_SEGMENTS) && (Block->Step[Axis_Z] <= DEFAULT_DROP_SEGMENTS))
    {
        Block->Distance = fabs(DistanceAxis[Axis_E]);
    }
    else
    {
        Block->Distance = sqrt(DistanceAxis[Axis_X] * DistanceAxis[Axis_X] + DistanceAxis[Axis_Y] * DistanceAxis[Axis_Y] + DistanceAxis[Axis_Z] * DistanceAxis[Axis_Z]);
    }

    if(Block->Step[Axis_E] == 0)
    {
        if(FeedRate < MIN_TRAVEL_FEEDRATE)
        {
            FeedRate = MIN_TRAVEL_FEEDRATE;
        }
    }
    else
    {
        if(FeedRate < MIN_FEEDRATE)
        {
            FeedRate = MIN_FEEDRATE;
        }
    }
    if(FeedRate <= 0.0)
    {
        FeedRate = MIN_TRAVEL_FEEDRATE;
    }

    FeedRate = FeedRate / 60.0;
    InverseDistance = 1.0 / Block->Distance;
    InverseSecond = FeedRate * InverseDistance;

    BufferNum = Planner_GetBufferNum(Planner);
    MicroSecond = (uint32_t)(1000000.0 / InverseSecond);
    if((BufferNum > 1) && (BufferNum < (PLANNER_BLOCK_BUFFER_SIZE * 0.5)))
    {
        if(MicroSecond < MIN_MICRO_SECOND)
        {
            InverseSecond = 1000000.0 / (MicroSecond + (uint32_t)(2 * (MIN_MICRO_SECOND - MicroSecond) / BufferNum));
        }
    }

    Block->NominalSpeed = Block->Distance * InverseSecond;
    Block->NominalSpeed_st = ceil(Block->BaseStep * InverseSecond);

    Planner->SpeedAxis[Axis_X] = DistanceAxis[Axis_X] * InverseSecond;
    if(fabs(Planner->SpeedAxis[Axis_X]) > MAX_SPEED_X)
    {
        SpeedFactor = min(SpeedFactor,MAX_SPEED_X / fabs(Planner->SpeedAxis[Axis_X]));
    }
    Planner->SpeedAxis[Axis_Y] = DistanceAxis[Axis_Y] * InverseSecond;
    if(fabs(Planner->SpeedAxis[Axis_Y]) > MAX_SPEED_Y)
    {
        SpeedFactor = min(SpeedFactor,MAX_SPEED_Y / fabs(Planner->SpeedAxis[Axis_Y]));
    }
    Planner->SpeedAxis[Axis_Z] = DistanceAxis[Axis_Z] * InverseSecond;
    if(fabs(Planner->SpeedAxis[Axis_Z]) > MAX_SPEED_Z)
    {
        SpeedFactor = min(SpeedFactor,MAX_SPEED_Z / fabs(Planner->SpeedAxis[Axis_Z]));
    }
    Planner->SpeedAxis[Axis_E] = DistanceAxis[Axis_E] * InverseSecond;
    if(fabs(Planner->SpeedAxis[Axis_E]) > MAX_SPEED_E)
    {
        SpeedFactor = min(SpeedFactor,MAX_SPEED_E / fabs(Planner->SpeedAxis[Axis_E]));
    }

    if(SpeedFactor < 1.0)
    {
        Planner->SpeedAxis[Axis_X] *= SpeedFactor;
        Planner->SpeedAxis[Axis_Y] *= SpeedFactor;
        Planner->SpeedAxis[Axis_Z] *= SpeedFactor;
        Planner->SpeedAxis[Axis_E] *= SpeedFactor;
        Block->NominalSpeed *= SpeedFactor;
        Block->NominalSpeed_st *= SpeedFactor;
    }
}

/**
  * @brief     计算加速度、步进加速度和定时器格式加速度
  * @param     Planner 运动规划器结构体
  * @param     Block 当前运动块
  * @retval    无
  */
static void Planner_CalculateAcceleration(PlannerTypedef* Planner,PlannerBlockTypedef* Block)
{
    double StepPerMM = Block->BaseStep / Block->Distance;

    if((Block->Step[Axis_X] == 0) && (Block->Step[Axis_Y] == 0) && (Block->Step[Axis_Z] == 0))
    {
        Block->Acceleration_st = ceil(RETRACT_ACCELERATION * StepPerMM);
    }
    else
    {
        Block->Acceleration_st = ceil(ACCELERATION * StepPerMM);
        if(((double)Block->Acceleration_st * (double)Block->Step[Axis_X] / (double)Block->BaseStep) > Planner->AccelerationAxis_st[Axis_X])
        {
            Block->Acceleration_st = Planner->AccelerationAxis_st[Axis_X];
        }
        if(((double)Block->Acceleration_st * (double)Block->Step[Axis_Y] / (double)Block->BaseStep) > Planner->AccelerationAxis_st[Axis_Y])
        {
            Block->Acceleration_st = Planner->AccelerationAxis_st[Axis_Y];
        }
        if(((double)Block->Acceleration_st * (double)Block->Step[Axis_E] / (double)Block->BaseStep) > Planner->AccelerationAxis_st[Axis_E])
        {
            Block->Acceleration_st = Planner->AccelerationAxis_st[Axis_E];
        }
        if(((double)Block->Acceleration_st * (double)Block->Step[Axis_Z] / (double)Block->BaseStep) > Planner->AccelerationAxis_st[Axis_Z])
        {
            Block->Acceleration_st = Planner->AccelerationAxis_st[Axis_Z];
        }
    }

    Block->Acceleration = Block->Acceleration_st / StepPerMM;
    Block->Acceleration_TIM = (long)((double)Block->Acceleration_st * 8.388608);
}

/**
  * @brief     计算SafeSpeed和EntrySpeed
  * @param     Planner 运动规划器结构体
  * @param     Block 当前运动块
  * @retval    无
  */
static void Planner_CalculateSafeSpeedAndEntrySpeed(PlannerTypedef* Planner,PlannerBlockTypedef* Block)
{
    double MaxJunctionSpeed = 0.0;
    double MaxJunctionSpeedFactor = 1.0;
    uint8_t BufferNum = 0;
    double Jerk[3] = {0.0,0.0,0.0};
    double AllowableSpeed = 0.0;

    MaxJunctionSpeed = MAX_JERK_XY / 2;
    if(Planner->SpeedAxis[Axis_Z] > MAX_JERK_Z / 2)
    {
        MaxJunctionSpeed = min(MaxJunctionSpeed,MAX_JERK_Z / 2);
    }
    if(Planner->SpeedAxis[Axis_E] > MAX_JERK_E / 2)
    {
        MaxJunctionSpeed = min(MaxJunctionSpeed,MAX_JERK_E / 2);
    }
    MaxJunctionSpeed = min(MaxJunctionSpeed,Block->NominalSpeed);
    Block->SafeSpeed = MaxJunctionSpeed;

    Block->MinEntrySpeed = MIN_SPEED;
    BufferNum = Planner_GetBufferNum(Planner);

    if((BufferNum > 1) && (Planner->LastNominalSpeed > 0.0001))
    {
        Jerk[0] = sqrt(pow((Planner->SpeedAxis[Axis_X] - Planner->LastSpeedAxis[Axis_X]),2) + pow((Planner->SpeedAxis[Axis_Y] - Planner->LastSpeedAxis[Axis_Y]),2));
        Jerk[1] = fabs(Planner->SpeedAxis[Axis_Z] - Planner->LastSpeedAxis[Axis_Z]);
        Jerk[2] = fabs(Planner->SpeedAxis[Axis_E] - Planner->LastSpeedAxis[Axis_E]);

        if(Jerk[0] > MAX_JERK_XY)
        {
            MaxJunctionSpeedFactor = MAX_JERK_XY / Jerk[0];
        }
        if(Jerk[1] > MAX_JERK_Z)
        {
            MaxJunctionSpeedFactor = min(MaxJunctionSpeedFactor,MAX_JERK_Z / Jerk[1]);
        }
        if(Jerk[2] > MAX_JERK_E)
        {
            MaxJunctionSpeedFactor = min(MaxJunctionSpeedFactor,MAX_JERK_E / Jerk[2]);
        }
        MaxJunctionSpeed = Block->NominalSpeed;
        MaxJunctionSpeed = min(Planner->LastNominalSpeed,MaxJunctionSpeed * MaxJunctionSpeedFactor);
    }
    Block->MaxEntrySpeed = MaxJunctionSpeed;

    AllowableSpeed = Planner_GetAllowableSpeed(-Block->Acceleration,MIN_SPEED,Block->Distance);
    Block->EntrySpeed = min(MaxJunctionSpeed,AllowableSpeed);

    if(Block->NominalSpeed <= AllowableSpeed)
    {
        Block->NominalLengthFlag = true;
    }
    else
    {
        Block->NominalLengthFlag = false;
    }
}

/**
  * @brief     计算梯形参数
  * @param     Block 当前运动块
  * @param     EntryFactor 进入速度/名义速度
  * @param     ExitFactor 退出速度/名义速度
  * @retval    无
  */
static void Planner_CalculateTrapezoid(PlannerBlockTypedef* Block,double EntryFactor,double ExitFactor)
{
    unsigned long InitialSpeed_st = 0;
    unsigned long FinalSpeed_st = 0;
    long Acceleration_st = 0;
    long AccelerationSteps = 0;
    long DecelerationSteps = 0;
    long PlateauSteps = 0;

#if ADVANCE
    long InitialAdvanceVolume_st = 0;
    long FinalAdvanceVolume_st = 0;
#endif

    InitialSpeed_st = ceil(Block->NominalSpeed_st * EntryFactor);
    FinalSpeed_st = ceil(Block->NominalSpeed_st * ExitFactor);

    if(InitialSpeed_st < 120)
    {
        InitialSpeed_st = 120;
    }
    if(FinalSpeed_st < 120)
    {
        FinalSpeed_st = 120;
    }

    Acceleration_st = Block->Acceleration_st;
    AccelerationSteps = ceil(Planner_CalculateAccelerationDistance(InitialSpeed_st,Block->NominalSpeed_st,Acceleration_st));
    DecelerationSteps = ceil(Planner_CalculateAccelerationDistance(Block->NominalSpeed_st,FinalSpeed_st,-Acceleration_st));
    PlateauSteps = Block->BaseStep - AccelerationSteps - DecelerationSteps;

    if(PlateauSteps < 0)
    {
        AccelerationSteps = ceil(Planner_CalculateIntersectionAccelerationDistance(InitialSpeed_st,FinalSpeed_st,Acceleration_st,Block->BaseStep));
        AccelerationSteps = max(AccelerationSteps,0);
        AccelerationSteps = min((long)AccelerationSteps,Block->BaseStep);
        PlateauSteps = 0;
        DecelerationSteps = AccelerationSteps + PlateauSteps;
    }

#if ADVANCE
    InitialAdvanceVolume_st = Block->AdvanceVolume_st * EntryFactor * EntryFactor;
    FinalAdvanceVolume_st = Block->AdvanceVolume_st * ExitFactor * ExitFactor;
#endif

    if(Block->Busy == false)
    {
        Block->AccelerationUntilStep = AccelerationSteps;
        Block->DecelerationAfterStep = AccelerationSteps + PlateauSteps;
        Block->InitialSpeed_st = InitialSpeed_st;
        Block->FinalSpeed_st = FinalSpeed_st;

#if ADVANCE
        Block->InitialAdvanceVolume_st = InitialAdvanceVolume_st;
        Block->FinalAdvanceVolume_st = FinalAdvanceVolume_st;
#endif
    }
}

/**
  * @brief     反向优化内核
  * @param     Cur 当前运动块
  * @param     Next 后一个运动块
  * @retval    是否更新
  */
static bool Planner_ReversePassKernel(PlannerBlockTypedef* Cur,PlannerBlockTypedef* Next)
{
    double NextEntrySpeed = 0.0;
    double NewCurEntrySpeed = 0.0;

    if((Next == NULL) || (Next->RecalculateFlag == true))
    {
        if(Cur->EntrySpeed != Cur->MaxEntrySpeed)
        {
            if(Next != NULL)
            {
                NextEntrySpeed = Next->EntrySpeed;
            }
            else
            {
                NextEntrySpeed = MIN_SPEED;
            }

            NewCurEntrySpeed = Planner_GetAllowableSpeed(-Cur->Acceleration,NextEntrySpeed,Cur->Distance);

            if(NewCurEntrySpeed > Cur->MaxEntrySpeed)
            {
                NewCurEntrySpeed = Cur->MaxEntrySpeed;
            }

            if(fabs(Cur->EntrySpeed - NewCurEntrySpeed) > 0.0001)
            {
                Cur->RecalculateFlag = true;
                if(Cur->Busy == true)
                {
                    Cur->RecalculateFlag = false;
                }
                else
                {
                    Cur->EntrySpeed = NewCurEntrySpeed;
                    return true;
                }
            }
        }
    }
    return false;
}

/**
  * @brief     反向优化
  * @param     Planner 运动规划器结构体
  * @retval    无
  */
static void Planner_ReversePass(PlannerTypedef* Planner)
{
    PlannerBlockTypedef* Cur = NULL;
    PlannerBlockTypedef* Next = NULL;
    uint8_t CurBlockBufferIndex = 0;
    uint8_t BlockBufferNoBusyIndex = 0;

    CurBlockBufferIndex = Planner_GetPrevBufferIndex(Planner->BlockBufferHead);
    BlockBufferNoBusyIndex = Planner->BlockBufferNoBusyIndex;

    while(CurBlockBufferIndex != BlockBufferNoBusyIndex)
    {
        Cur = &Planner->Block[CurBlockBufferIndex];

        if(Planner_ReversePassKernel(Cur,Next) == false)
        {
            return;
        }

        Next = Cur;
        CurBlockBufferIndex = Planner_GetPrevBufferIndex(CurBlockBufferIndex);
        while(Planner->BlockBufferNoBusyIndex != BlockBufferNoBusyIndex)
        {
            if(CurBlockBufferIndex == BlockBufferNoBusyIndex)
            {
                return;
            }
            BlockBufferNoBusyIndex = Planner_GetNextBufferIndex(BlockBufferNoBusyIndex);
        }
    }
}

/**
  * @brief     前向优化内核
  * @param     Prev 前一个运动块
  * @param     Cur 当前运动块
  * @retval    无
  */
static void Planner_ForwardPassKernel(PlannerBlockTypedef* Prev,PlannerBlockTypedef* Cur)
{
    double NewExitSpeed = 0.0;

    if(Cur->EntrySpeed > Prev->EntrySpeed)
    {
        NewExitSpeed = Planner_GetAllowableSpeed(-Prev->Acceleration,Prev->EntrySpeed,Prev->Distance);

        if(NewExitSpeed < Cur->EntrySpeed)
        {
            if(NewExitSpeed < Cur->MinEntrySpeed)
            {
                NewExitSpeed = Cur->MinEntrySpeed;
            }
            Cur->EntrySpeed = NewExitSpeed;
            Cur->MaxEntrySpeed = NewExitSpeed;
            Cur->RecalculateFlag = true;
        }
    }

    Cur->MinEntrySpeed = Cur->EntrySpeed;
}

/**
  * @brief     重新计算梯形曲线
  * @param     Planner 运动规划器结构体
  * @retval    无
  */
static void Planner_RecalculateTrapezoid(PlannerTypedef* Planner)
{
    PlannerBlockTypedef* PrevBlock = NULL;
    PlannerBlockTypedef* CurBlock = NULL;
    uint8_t CurBlockIndex = 0;
    uint8_t HeadBlockIndex = 0;
    double CurEntrySpeed = 0.0;
    double NextEntrySpeed = 0.0;

    CurBlockIndex = Planner->BlockBufferTail;
    HeadBlockIndex = Planner->BlockBufferHead;

    while(CurBlockIndex != HeadBlockIndex)
    {
        CurBlock = &Planner->Block[CurBlockIndex];

        if(CurBlock->RecalculateFlag == true)
        {
            if(PrevBlock == NULL)
            {
                CurBlock->EntrySpeed = CurBlock->MinEntrySpeed;
                NextEntrySpeed = CurBlock->MinEntrySpeed;
            }
            else
            {
                PrevBlock->RecalculateFlag = true;

                if(PrevBlock->Busy == true)
                {
                    CurBlock->EntrySpeed = CurBlock->MinEntrySpeed;
                }
                else
                {
                    if(CurBlock->EntrySpeed != CurBlock->MinEntrySpeed)
                    {
                        Planner_ForwardPassKernel(PrevBlock,CurBlock);
                    }
                    CurEntrySpeed = NextEntrySpeed;
                    NextEntrySpeed = CurBlock->EntrySpeed;
                    Planner_CalculateTrapezoid(PrevBlock,CurEntrySpeed / PrevBlock->NominalSpeed,NextEntrySpeed / PrevBlock->NominalSpeed);
                }

                PrevBlock->RecalculateFlag = false;
            }
        }

        PrevBlock = CurBlock;
        CurBlockIndex = Planner_GetNextBufferIndex(CurBlockIndex);
    }

    if(PrevBlock && (PrevBlock->RecalculateFlag == true))
    {
        if(PrevBlock->Busy == false)
        {
            CurEntrySpeed = NextEntrySpeed;
            NextEntrySpeed = MIN_SPEED;
            Planner_CalculateTrapezoid(PrevBlock,CurEntrySpeed / PrevBlock->NominalSpeed,NextEntrySpeed / PrevBlock->NominalSpeed);
            PrevBlock->RecalculateFlag = false;
        }
    }
}

/**
  * @brief     重新计算Block缓冲区
  * @param     Planner 运动规划器结构体
  * @retval    无
  */
static void Planner_Recalculate(PlannerTypedef* Planner)
{
    Planner_ReversePass(Planner);
    Planner_RecalculateTrapezoid(Planner);
}

#if ADVANCE
/**
  * @brief     计算预挤出参数
  * @param     Planner 运动规划器结构体
  * @param     Block 当前运动块
  * @retval    无
  */
static void Planner_CalculateAdvance(PlannerTypedef* Planner,PlannerBlockTypedef* Block)
{
    long AccelerationDistanceStep = 0;
    double AdvanceVolume = 0.0;
    double AdvanceVolume_st = 0.0;

    if((Block->Step[Axis_E] == 0) || ((Block->Step[Axis_X] == 0) && (Block->Step[Axis_Y] == 0) && (Block->Step[Axis_Z] == 0)))
    {
        Block->AdvanceVolume_st = 0;
        Block->AdvanceSpeed_st = 0.0;
    }
    else
    {
        AccelerationDistanceStep = Planner_CalculateAccelerationDistance(0,Block->NominalSpeed_st,Block->Acceleration_st);
        AdvanceVolume = ADVANCE_K * (Planner->SpeedAxis[Axis_E] * Planner->SpeedAxis[Axis_E]) * (ADVANCE_EXTRUDER_HEAD_AREA * ADVANCE_EXTRUDER_HEAD_AREA);
        AdvanceVolume_st = ADVANCE_STEP_PER_CUBIC_MM * 256 * AdvanceVolume;
        Block->AdvanceVolume_st = AdvanceVolume_st;

        if(AccelerationDistanceStep == 0)
        {
            Block->AdvanceSpeed_st = 0;
        }
        else
        {
            Block->AdvanceSpeed_st = AdvanceVolume_st / (double)AccelerationDistanceStep;
        }
    }
}
#endif

/**
  * @brief     直线补差函数
  * @param     Planner 运动规划器结构体
  * @param     X/Y/Z/E 目标坐标
  * @param     FeedRate 进给速度
  * @retval    无
  */
void Planner_BufferLine(PlannerTypedef* Planner,const double* X,const double* Y,const double* Z,const double* E,double FeedRate)
{
    uint8_t NextBlockBufferHead = 0;
    PlannerBlockTypedef* Block = NULL;

    NextBlockBufferHead = Planner_GetNextBufferIndex(Planner->BlockBufferHead);

    while(NextBlockBufferHead == Planner->BlockBufferTail)
    {
    }

    Block = &Planner->Block[Planner->BlockBufferHead];
    Block->Busy = false;

    Planner->TargetStep[Axis_X] = (long)(*X * Planner->StepPerMM[Axis_X]);
    Planner->TargetStep[Axis_Y] = (long)(*Y * Planner->StepPerMM[Axis_Y]);
    Planner->TargetStep[Axis_Z] = (long)(*Z * Planner->StepPerMM[Axis_Z]);
    Planner->TargetStep[Axis_E] = (long)(*E * Planner->StepPerMM[Axis_E]);

    Block->Step[Axis_X] = labs(Planner->TargetStep[Axis_X] - Planner->CurrentStep[Axis_X]);
    Block->Step[Axis_Y] = labs(Planner->TargetStep[Axis_Y] - Planner->CurrentStep[Axis_Y]);
    Block->Step[Axis_Z] = labs(Planner->TargetStep[Axis_Z] - Planner->CurrentStep[Axis_Z]);
    Block->Step[Axis_E] = labs(Planner->TargetStep[Axis_E] - Planner->CurrentStep[Axis_E]) * Planner->ExtrudeMultiply / 100;

    Block->BaseStep = max(Block->Step[Axis_X],max(Block->Step[Axis_Y],max(Block->Step[Axis_Z],Block->Step[Axis_E])));
    if(Block->BaseStep <= DEFAULT_DROP_SEGMENTS)
    {
        return;
    }

    if(Planner->TargetStep[Axis_X] < Planner->CurrentStep[Axis_X]){Block->Dir[Axis_X] = -1;}else{Block->Dir[Axis_X] = 1;}
    if(Planner->TargetStep[Axis_Y] < Planner->CurrentStep[Axis_Y]){Block->Dir[Axis_Y] = -1;}else{Block->Dir[Axis_Y] = 1;}
    if(Planner->TargetStep[Axis_Z] < Planner->CurrentStep[Axis_Z]){Block->Dir[Axis_Z] = -1;}else{Block->Dir[Axis_Z] = 1;}
    if(Planner->TargetStep[Axis_E] < Planner->CurrentStep[Axis_E]){Block->Dir[Axis_E] = -1;}else{Block->Dir[Axis_E] = 1;}

    Planner_CalculateSpeed(Planner,Block,FeedRate);
    Planner_CalculateAcceleration(Planner,Block);
    Planner_CalculateSafeSpeedAndEntrySpeed(Planner,Block);
    Block->RecalculateFlag = true;

    memcpy(Planner->LastSpeedAxis,Planner->SpeedAxis,sizeof(Planner->LastSpeedAxis));
    Planner->LastNominalSpeed = Block->NominalSpeed;

#if ADVANCE
    Planner_CalculateAdvance(Planner,Block);
#endif

    Planner_CalculateTrapezoid(Block,Block->EntrySpeed / Block->NominalSpeed,Block->SafeSpeed / Block->NominalSpeed);

    Planner->BlockBufferHead = NextBlockBufferHead;
    memcpy(Planner->CurrentStep,Planner->TargetStep,sizeof(Planner->TargetStep));

    Planner_Recalculate(Planner);

    Motor_EnableAllEN();
    BasicTimer7_Enable();
}

/**
 * @brief     圆弧补差
 * @param     Position 当前坐标
 * @param     target 目标坐标
 * @param     Offset 圆心偏移
 * @param     Axis0/Axis1 圆弧所在平面
 * @param     AxisLinear 线性轴
 * @param     AxisExturder 挤出轴
 * @param     FeedRate 进给速度
 * @param     Radius 圆弧半径
 * @param     IsClockWise 是否顺时针
 */
void Planner_DrawArc(PlannerTypedef* Planner,double* Position, double* target, double *Offset,uint8_t Axis0, uint8_t Axis1, uint8_t AxisLinear,uint8_t AxisExturder, double FeedRate, double Radius, bool IsClockWise)
{
    double CenterAxis0 = 0.0;
    double CenterAxis1 = 0.0;
    double LinearTravel = 0.0;
    double ExtruderTravel = 0.0;
    double StartVectorAxis0 = 0.0;
    double StartVectorAxis1 = 0.0;
    double EndVectorAxis0 = 0.0;
    double EndVectorAxis1 = 0.0;
    double Radian = 0.0;
    double ArcLength = 0.0;
    double Travel = 0.0;
    uint32_t SegmentNumber = 0;
    double ThetaSegment = 0.0;
    double LinearSegment = 0.0;
    double ExtruderSegment = 0.0;
    double ArcTarget[4] = {0.0,0.0,0.0,0.0};
    double Angle = 0.0;
    uint32_t i = 0;

    CenterAxis0 = Position[Axis0] + Offset[Axis0];
    CenterAxis1 = Position[Axis1] + Offset[Axis1];
    LinearTravel = target[AxisLinear] - Position[AxisLinear];
    ExtruderTravel = target[AxisExturder] - Position[AxisExturder];

    StartVectorAxis0 = -Offset[Axis0];
    StartVectorAxis1 = -Offset[Axis1];
    EndVectorAxis0 = target[Axis0] - CenterAxis0;
    EndVectorAxis1 = target[Axis1] - CenterAxis1;

    Radian = atan2(StartVectorAxis0 * EndVectorAxis1 - StartVectorAxis1 * EndVectorAxis0,
                   StartVectorAxis0 * EndVectorAxis0 + StartVectorAxis1 * EndVectorAxis1);
    if(Radian < 0)
    {
        Radian += 2 * PI;
    }
    if(IsClockWise)
    {
        Radian -= 2 * PI;
    }

    ArcLength = fabs(Radian * Radius);
    Travel = hypot(ArcLength,fabs(LinearTravel));
    if(Travel < 1e-6)
    {
        return;
    }

    SegmentNumber = (uint32_t)ceil(ArcLength / ARC_SEGMENT);
    if(SegmentNumber < MIN_ARC_SEGMENTS)
    {
        SegmentNumber = MIN_ARC_SEGMENTS;
    }

    ThetaSegment = Radian / SegmentNumber;
    LinearSegment = LinearTravel / SegmentNumber;
    ExtruderSegment = ExtruderTravel / SegmentNumber;
    ArcTarget[AxisLinear] = Position[AxisLinear];
    ArcTarget[AxisExturder] = Position[AxisExturder];

    for(i = 1;i < SegmentNumber;i++)
    {
        Angle = i * ThetaSegment;
        ArcTarget[Axis0] = CenterAxis0 + (StartVectorAxis0 * cos(Angle) - StartVectorAxis1 * sin(Angle));
        ArcTarget[Axis1] = CenterAxis1 + (StartVectorAxis0 * sin(Angle) + StartVectorAxis1 * cos(Angle));
        ArcTarget[AxisLinear] += LinearSegment;
        ArcTarget[AxisExturder] += ExtruderSegment;

        Stopper_SoftwareEndStops(&Stopper,ArcTarget);
        Planner_BufferLine(Planner,&ArcTarget[Axis0],&ArcTarget[Axis1],&ArcTarget[AxisLinear],&ArcTarget[AxisExturder],FeedRate);
    }

    Planner_BufferLine(Planner,&target[Axis0],&target[Axis1],&target[AxisLinear],&target[AxisExturder],FeedRate);
}

/**
  * @brief     设置规划器当前坐标
  * @param     Planner 规划器结构体
  * @retval    无
  */
void Planner_SetCurPosition(PlannerTypedef* Planner,double Position_X,double Position_Y,double Position_Z,double Position_E)
{
    Planner->CurrentStep[Axis_X] = (long)(Position_X * Planner->StepPerMM[Axis_X]);
    Planner->CurrentStep[Axis_Y] = (long)(Position_Y * Planner->StepPerMM[Axis_Y]);
    Planner->CurrentStep[Axis_Z] = (long)(Position_Z * Planner->StepPerMM[Axis_Z]);
    Planner->CurrentStep[Axis_E] = (long)(Position_E * Planner->StepPerMM[Axis_E]);
}

/**
  * @brief     设置某个轴的当前坐标
  * @param     Planner 规划器结构体
  * @param     SingleAxis 目标轴
  * @param     Position_SingleAxis 目标坐标
  * @retval    无
  */
void Planner_SetSingleAxisCurPosition(PlannerTypedef* Planner,Axis SingleAxis,double Position_SingleAxis)
{
    switch(SingleAxis)
    {
        case Axis_X:
        {
            Planner->CurrentStep[Axis_X] = Position_SingleAxis * Planner->StepPerMM[Axis_X];
            break;
        }
        case Axis_Y:
        {
            Planner->CurrentStep[Axis_Y] = Position_SingleAxis * Planner->StepPerMM[Axis_Y];
            break;
        }
        case Axis_Z:
        {
            Planner->CurrentStep[Axis_Z] = Position_SingleAxis * Planner->StepPerMM[Axis_Z];
            break;
        }
        case Axis_E:
        {
            Planner->CurrentStep[Axis_E] = Position_SingleAxis * Planner->StepPerMM[Axis_E];
            break;
        }
    }
}
