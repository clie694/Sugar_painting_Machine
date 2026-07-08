#include "Stepper.h"

#include "GPIO_Heater.h"
#include "Systemparameter.h"

#include "freertos/FreeRTOS.h"

static portMUX_TYPE BSP_StepperMux = portMUX_INITIALIZER_UNLOCKED;

static void BSP_StepperManageCallback(void)
{
    Stepper_Handler(&StepperStructure);
}

static void BSP_StepperPulseCallback(void)
{
    Pulse_Handler(&StepperStructure);
}

// hard fault前关闭所有功率输出
void Motion_EmergencyShutdown(void)
{
    BasicTimer7_Disable();
    Timer1_Disable();

    MOTOR_X_CLK_RESET();
    MOTOR_Y_CLK_RESET();
    MOTOR_Z_CLK_RESET();
    MOTOR_E_CLK_RESET();

    MoterGPIO_DisableAllEN();
    HeaterGPIO_Disable();
}

static void Motion_EndstopAbort(StepperTypedef* StepperStructure,StopperAxis Axis)
{
    uint8_t i = 0;

    Stopper.EndStopHit[Axis] = true;
    Stopper.TrigStep[Axis] = StepperStructure->PositionCount[Axis];
    if(Stopper.PlatformCheck == true)
    {
        if(StepperStructure->CurrentBlock != NULL)
        {
            StepperStructure->CompletedCount = StepperStructure->CurrentBlock->BaseStep;
            StepperStructure->CurrentBlock = NULL;
            Planner_MoveBufferTail(&Planner);
        }
        return;
    }
    System.XYZ.Stop = true;

    Motion_EmergencyShutdown();

    for(i = 0;i < AXIS_NUM;i++)
    {
        StepperStructure->IsSendPulse[i] = false;
    }
    StepperStructure->CompletedCount = 0;
    StepperStructure->CurrentBlock = NULL;
    Planner_ClearBuffer(&Planner);
}

/**
  * @brief     与Stepper同步位置
  * @param     StepperStructure 步进结构体
  * @retval    无
  */
void Motion_SyncPositionFromStepper(StepperTypedef* StepperStructure)
{
    uint8_t i = 0;
    long PositionCount[AXIS_NUM] = {0};

    portENTER_CRITICAL(&BSP_StepperMux);
    for(i = 0;i < AXIS_NUM;i++)
    {
        PositionCount[i] = StepperStructure->PositionCount[i];
    }
    portEXIT_CRITICAL(&BSP_StepperMux);

    for(i = 0;i < AXIS_NUM;i++)
    {
        System.XYZ.CurrentPosition[i] = (double)PositionCount[i] / Planner.StepPerMM[i];
        System.XYZ.TargetPosition[i] = System.XYZ.CurrentPosition[i];
        Planner.CurrentStep[i] = PositionCount[i];
        Planner.TargetStep[i] = PositionCount[i];
    }
}

/**
  * @brief     步进结构体初始化函数
  * @param     StepperStructure 步进结构体
  * @retval    无
  */
void Stepper_Init(StepperTypedef* StepperStructure)
{
    uint8_t i = 0;

    StepperStructure->CurrentBlock = NULL;

    for(i = 0;i < AXIS_NUM;i++)
    {
        StepperStructure->Count[i] = 0;
    }
    StepperStructure->CompletedCount = 0;

    for(i = 0;i < AXIS_NUM;i++)
    {
        StepperStructure->PositionCount[i] = 0;
        StepperStructure->DirectionCount[i] = 0;
        StepperStructure->IsSendPulse[i] = false;
    }

    StepperStructure->StepperLoop = 0;
    StepperStructure->NominalLoop = 0;
    StepperStructure->DecelerationTimer = 0;
    StepperStructure->AccelerationTimer = 0;
    StepperStructure->NominalTimer = 0;

#if ADVANCE
    StepperStructure->CurAdvanceVolumeMicroStep = 0;
    StepperStructure->LastAdvanceVolumeStep = 0;
    StepperStructure->CurAdvanceVolumeStep = 0;
    StepperStructure->IsAccelerating = false;
    StepperStructure->IsDecelerating = false;
#endif

    BasicTimer7_RegisterCallback(BSP_StepperManageCallback);
    Timer1_RegisterCallback(BSP_StepperPulseCallback);
}

/**
  * @brief     计算定时器时间
  * @param     StepperStructure 步进结构体
  * @param     Speed_st 步进速度
  * @retval    定时器周期us
  */
static long Stepper_CalculateTimer(StepperTypedef* StepperStructure,long Speed_st)
{
    long Timer = 0;

    if(Speed_st == 0)
    {
        Speed_st = 1;
    }

    if(Speed_st > MAX_STEP_FREQUENCY)
    {
        Speed_st = MAX_STEP_FREQUENCY;
    }

    if(Speed_st > 20000)
    {
        StepperStructure->StepperLoop = 4;
    }
    else if((Speed_st > 10000) && (Speed_st <= 20000))
    {
        StepperStructure->StepperLoop = 2;
    }
    else
    {
        StepperStructure->StepperLoop = 1;
    }

    Timer = (long)((uint64_t)TIMER_CLOCK * StepperStructure->StepperLoop) / Speed_st;
    if(Timer < 100)
    {
        Timer = 100;
    }
    return Timer;
}

/**
  * @brief     梯形曲线参数初始化
  * @param     StepperStructure 步进结构体
  * @retval    无
  */
static void Stepper_TrapezoidGeneratorReset(StepperTypedef* StepperStructure)
{
    StepperStructure->DecelerationTimer = 0;
    StepperStructure->NominalTimer = Stepper_CalculateTimer(StepperStructure,StepperStructure->CurrentBlock->NominalSpeed_st);
    StepperStructure->NominalLoop = StepperStructure->StepperLoop;
    StepperStructure->AccelerationTimer = Stepper_CalculateTimer(StepperStructure,StepperStructure->CurrentBlock->InitialSpeed_st);
    BasicTimer7_SetPeriodUS(StepperStructure->AccelerationTimer);
}

/**
  * @brief     步进中断，ps:在电机管理定时器中执行
  * @param     StepperStructure 步进结构体
  * @retval    无
  */
void Stepper_Handler(StepperTypedef* StepperStructure)
{
    uint8_t i = 0;
    unsigned long Timer = 0;
    static unsigned long AccelerationSpeed_st = 0;

#if ADVANCE
    long DeltaAdvanceVolumnMicroStep = 0;
    long DeltaAdvanceVolumnStep = 0;
#endif

    if(StepperStructure->CurrentBlock == NULL)
    {
        StepperStructure->CurrentBlock = Planner_GetTailBlock(&Planner);

        if(StepperStructure->CurrentBlock != NULL)
        {
            AccelerationSpeed_st = 0;
            StepperStructure->CurrentBlock->Busy = true;
            Planner.BlockBufferNoBusyIndex = Planner_GetNextBufferIndex(Planner.BlockBufferNoBusyIndex);
            Stepper_TrapezoidGeneratorReset(StepperStructure);

            StepperStructure->Count[Axis_X] = -(StepperStructure->CurrentBlock->BaseStep >> 1);
            StepperStructure->Count[Axis_Y] = StepperStructure->Count[Axis_X];
            StepperStructure->Count[Axis_Z] = StepperStructure->Count[Axis_X];
            StepperStructure->Count[Axis_E] = StepperStructure->Count[Axis_X];
            StepperStructure->CompletedCount = 0;

#if ADVANCE
            StepperStructure->CurAdvanceVolumeMicroStep = StepperStructure->CurrentBlock->InitialAdvanceVolume_st;
            StepperStructure->LastAdvanceVolumeStep = StepperStructure->CurAdvanceVolumeMicroStep >> 8;
#endif
        }
        else
        {
            BasicTimer7_SetPeriodUS(2000);
        }
    }

    if(StepperStructure->CurrentBlock != NULL)
    {
        if(StepperStructure->CurrentBlock->Dir[Axis_X] == -1)
        {
            MoterGPIO_SetDIR(DIR_X,Direction_SmallNum);
            StepperStructure->DirectionCount[Axis_X] = -1;

            if(Stopper.HardwareEndStop[Stopper_Min] == true)
            {
                Stopper.CurStopperState[Stopper_XMin] = Stopper_GetXMinState();
                if((Stopper.CurStopperState[Stopper_XMin] == true) && (Stopper.LastStopperState[Stopper_XMin] == true) && (StepperStructure->CurrentBlock->Step[Axis_X] > 0))
                {
                    Motion_EndstopAbort(StepperStructure,Stopper_X);
                    return;
                }
                Stopper.LastStopperState[Stopper_XMin] = Stopper.CurStopperState[Stopper_XMin];
            }
        }
        else
        {
            MoterGPIO_SetDIR(DIR_X,Direction_BigNum);
            StepperStructure->DirectionCount[Axis_X] = 1;

            if(Stopper.HardwareEndStop[Stopper_Max] == true)
            {
                Stopper.CurStopperState[Stopper_XMax] = Stopper_GetXMaxState();
                if((Stopper.CurStopperState[Stopper_XMax] == true) && (Stopper.LastStopperState[Stopper_XMax] == true) && (StepperStructure->CurrentBlock->Step[Axis_X] > 0))
                {
                    Motion_EndstopAbort(StepperStructure,Stopper_X);
                    return;
                }
                Stopper.LastStopperState[Stopper_XMax] = Stopper.CurStopperState[Stopper_XMax];
            }
        }

        if(StepperStructure->CurrentBlock->Dir[Axis_Y] == -1)
        {
            MoterGPIO_SetDIR(DIR_Y,Direction_SmallNum);
            StepperStructure->DirectionCount[Axis_Y] = -1;

            if(Stopper.HardwareEndStop[Stopper_Min] == true)
            {
                Stopper.CurStopperState[Stopper_YMin] = Stopper_GetYMinState();
                if((Stopper.CurStopperState[Stopper_YMin] == true) && (Stopper.LastStopperState[Stopper_YMin] == true) && (StepperStructure->CurrentBlock->Step[Axis_Y] > 0))
                {
                    Motion_EndstopAbort(StepperStructure,Stopper_Y);
                    return;
                }
                Stopper.LastStopperState[Stopper_YMin] = Stopper.CurStopperState[Stopper_YMin];
            }
        }
        else
        {
            MoterGPIO_SetDIR(DIR_Y,Direction_BigNum);
            StepperStructure->DirectionCount[Axis_Y] = 1;

            if(Stopper.HardwareEndStop[Stopper_Max] == true)
            {
                Stopper.CurStopperState[Stopper_YMax] = Stopper_GetYMaxState();
                if((Stopper.CurStopperState[Stopper_YMax] == true) && (Stopper.LastStopperState[Stopper_YMax] == true) && (StepperStructure->CurrentBlock->Step[Axis_Y] > 0))
                {
                    Motion_EndstopAbort(StepperStructure,Stopper_Y);
                    return;
                }
                Stopper.LastStopperState[Stopper_YMax] = Stopper.CurStopperState[Stopper_YMax];
            }
        }

        if(StepperStructure->CurrentBlock->Dir[Axis_Z] == -1)
        {
            MoterGPIO_SetDIR(DIR_Z,Direction_SmallNum);
            StepperStructure->DirectionCount[Axis_Z] = -1;

            if(Stopper.HardwareEndStop[Stopper_Min] == true)
            {
                Stopper.CurStopperState[Stopper_ZMin] = Stopper_GetZMinState();
                if((Stopper.CurStopperState[Stopper_ZMin] == true) && (Stopper.LastStopperState[Stopper_ZMin] == true) && (StepperStructure->CurrentBlock->Step[Axis_Z] > 0))
                {
                    Motion_EndstopAbort(StepperStructure,Stopper_Z);
                    return;
                }
                Stopper.LastStopperState[Stopper_ZMin] = Stopper.CurStopperState[Stopper_ZMin];
            }
        }
        else
        {
            MoterGPIO_SetDIR(DIR_Z,Direction_BigNum);
            StepperStructure->DirectionCount[Axis_Z] = 1;
        }

        if(StepperStructure->CurrentBlock->Dir[Axis_E] == -1)
        {
            MoterGPIO_SetDIR(DIR_E,Direction_SmallNum);
            StepperStructure->DirectionCount[Axis_E] = -1;
        }
        else
        {
            MoterGPIO_SetDIR(DIR_E,Direction_BigNum);
            StepperStructure->DirectionCount[Axis_E] = 1;
        }

#if ADVANCE
        if(StepperStructure->CompletedCount < StepperStructure->CurrentBlock->AccelerationUntilStep)
        {
            StepperStructure->IsAccelerating = true;
        }
        else
        {
            StepperStructure->IsAccelerating = false;
        }

        if(StepperStructure->CompletedCount >= StepperStructure->CurrentBlock->DecelerationAfterStep)
        {
            StepperStructure->IsDecelerating = true;
        }
        else
        {
            StepperStructure->IsDecelerating = false;
        }

        if(StepperStructure->IsAccelerating)
        {
            DeltaAdvanceVolumnMicroStep = StepperStructure->CurrentBlock->AdvanceSpeed_st;
        }
        else if(StepperStructure->IsDecelerating)
        {
            DeltaAdvanceVolumnMicroStep = -StepperStructure->CurrentBlock->AdvanceSpeed_st;
        }
        else
        {
            DeltaAdvanceVolumnMicroStep = 0;
        }
#endif

        if(StepperStructure->CompletedCount < StepperStructure->CurrentBlock->BaseStep)
        {
            for(i = 0;i < StepperStructure->StepperLoop;i++)
            {
                StepperStructure->IsSendPulse[Axis_X] = false;
                StepperStructure->IsSendPulse[Axis_Y] = false;
                StepperStructure->IsSendPulse[Axis_Z] = false;
                StepperStructure->IsSendPulse[Axis_E] = false;

#if ADVANCE
                if(StepperStructure->IsDecelerating || StepperStructure->IsAccelerating)
                {
                    StepperStructure->CurAdvanceVolumeMicroStep += DeltaAdvanceVolumnMicroStep;

                    if(StepperStructure->CurAdvanceVolumeMicroStep > StepperStructure->CurrentBlock->AdvanceVolume_st)
                    {
                        StepperStructure->CurAdvanceVolumeMicroStep = StepperStructure->CurrentBlock->AdvanceVolume_st;
                    }
                    if(StepperStructure->CurAdvanceVolumeMicroStep < StepperStructure->CurrentBlock->FinalAdvanceVolume_st)
                    {
                        StepperStructure->CurAdvanceVolumeMicroStep = StepperStructure->CurrentBlock->FinalAdvanceVolume_st;
                    }
                }

                StepperStructure->CurAdvanceVolumeStep = StepperStructure->CurAdvanceVolumeMicroStep >> 8;
                DeltaAdvanceVolumnStep = StepperStructure->CurAdvanceVolumeStep - StepperStructure->LastAdvanceVolumeStep;
                StepperStructure->LastAdvanceVolumeStep = StepperStructure->CurAdvanceVolumeStep;
                StepperStructure->Count[Axis_E] += DeltaAdvanceVolumnStep;
#endif

                StepperStructure->Count[Axis_X] += StepperStructure->CurrentBlock->Step[Axis_X];
                if(StepperStructure->Count[Axis_X] > 0)
                {
                    MOTOR_X_CLK_SET();
                    StepperStructure->Count[Axis_X] -= StepperStructure->CurrentBlock->BaseStep;
                    StepperStructure->PositionCount[Axis_X] += StepperStructure->DirectionCount[Axis_X];
                    StepperStructure->IsSendPulse[Axis_X] = true;
                }

                StepperStructure->Count[Axis_Y] += StepperStructure->CurrentBlock->Step[Axis_Y];
                if(StepperStructure->Count[Axis_Y] > 0)
                {
                    MOTOR_Y_CLK_SET();
                    StepperStructure->Count[Axis_Y] -= StepperStructure->CurrentBlock->BaseStep;
                    StepperStructure->PositionCount[Axis_Y] += StepperStructure->DirectionCount[Axis_Y];
                    StepperStructure->IsSendPulse[Axis_Y] = true;
                }

                StepperStructure->Count[Axis_Z] += StepperStructure->CurrentBlock->Step[Axis_Z];
                if(StepperStructure->Count[Axis_Z] > 0)
                {
                    MOTOR_Z_CLK_SET();
                    StepperStructure->Count[Axis_Z] -= StepperStructure->CurrentBlock->BaseStep;
                    StepperStructure->PositionCount[Axis_Z] += StepperStructure->DirectionCount[Axis_Z];
                    StepperStructure->IsSendPulse[Axis_Z] = true;
                }

                StepperStructure->Count[Axis_E] += StepperStructure->CurrentBlock->Step[Axis_E];
                if(StepperStructure->Count[Axis_E] > 0)
                {
                    MOTOR_E_CLK_SET();
                    StepperStructure->Count[Axis_E] -= StepperStructure->CurrentBlock->BaseStep;
                    StepperStructure->PositionCount[Axis_E] += StepperStructure->DirectionCount[Axis_E];
                    StepperStructure->IsSendPulse[Axis_E] = true;
                }

                if((StepperStructure->IsSendPulse[Axis_X] == true) || (StepperStructure->IsSendPulse[Axis_Y] == true)
                || (StepperStructure->IsSendPulse[Axis_Z] == true) || (StepperStructure->IsSendPulse[Axis_E] == true))
                {
                    Timer1_Enable();
                }

                StepperStructure->CompletedCount++;
                if(StepperStructure->CompletedCount >= StepperStructure->CurrentBlock->BaseStep)
                {
                    break;
                }
            }
        }

        if(StepperStructure->CompletedCount < StepperStructure->CurrentBlock->AccelerationUntilStep)
        {
            uint64_t t_us = StepperStructure->AccelerationTimer;
            uint64_t temp = (uint64_t)StepperStructure->CurrentBlock->Acceleration_st * t_us;
            uint32_t speed_inc = (uint32_t)(temp / 1000000UL);

            AccelerationSpeed_st = StepperStructure->CurrentBlock->InitialSpeed_st + speed_inc;
            if(AccelerationSpeed_st > StepperStructure->CurrentBlock->NominalSpeed_st)
            {
                AccelerationSpeed_st = StepperStructure->CurrentBlock->NominalSpeed_st;
            }

            Timer = Stepper_CalculateTimer(StepperStructure,AccelerationSpeed_st);
            BasicTimer7_SetPeriodUS(Timer);
            StepperStructure->AccelerationTimer += Timer;
        }
        else if(StepperStructure->CompletedCount >= StepperStructure->CurrentBlock->DecelerationAfterStep)
        {
            uint64_t t_us = StepperStructure->DecelerationTimer;
            uint64_t temp = (uint64_t)StepperStructure->CurrentBlock->Acceleration_st * t_us;
            uint32_t speed_dec = (uint32_t)(temp / 1000000UL);
            uint32_t current_speed = StepperStructure->CurrentBlock->NominalSpeed_st;

            if(speed_dec < current_speed)
            {
                current_speed = current_speed - speed_dec;
            }
            else
            {
                current_speed = StepperStructure->CurrentBlock->FinalSpeed_st;
            }
            if(current_speed < StepperStructure->CurrentBlock->FinalSpeed_st)
            {
                current_speed = StepperStructure->CurrentBlock->FinalSpeed_st;
            }

            Timer = Stepper_CalculateTimer(StepperStructure,current_speed);
            BasicTimer7_SetPeriodUS(Timer);
            StepperStructure->DecelerationTimer += Timer;
        }
        else
        {
            BasicTimer7_SetPeriodUS(StepperStructure->NominalTimer);
            StepperStructure->StepperLoop = StepperStructure->NominalLoop;
        }

        if(StepperStructure->CompletedCount >= StepperStructure->CurrentBlock->BaseStep)
        {
            StepperStructure->CurrentBlock = NULL;
            Planner_MoveBufferTail(&Planner);
        }
    }
}

/**
  * @brief     脉冲中断，ps:在脉冲定时器中执行
  * @param     StepperStructure 步进结构体
  * @retval    无
  */
void Pulse_Handler(StepperTypedef* StepperStructure)
{
    if(StepperStructure->IsSendPulse[Axis_X] == true)
    {
        MOTOR_X_CLK_RESET();
        StepperStructure->IsSendPulse[Axis_X] = false;
    }
    if(StepperStructure->IsSendPulse[Axis_Y] == true)
    {
        MOTOR_Y_CLK_RESET();
        StepperStructure->IsSendPulse[Axis_Y] = false;
    }
    if(StepperStructure->IsSendPulse[Axis_Z] == true)
    {
        MOTOR_Z_CLK_RESET();
        StepperStructure->IsSendPulse[Axis_Z] = false;
    }
    if(StepperStructure->IsSendPulse[Axis_E] == true)
    {
        MOTOR_E_CLK_RESET();
        StepperStructure->IsSendPulse[Axis_E] = false;
    }

    Timer1_Disable();
}

/**
  * @brief     设置Stepper结构体中当前位置参数
  * @param     StepperStructure 步进结构体
  * @retval    无
  */
void Stepper_SetCurPosition(StepperTypedef* StepperStructure,double Position_X,double Position_Y,double Position_Z,double Position_E)
{
    StepperStructure->PositionCount[Axis_X] = (long)(Position_X * Planner.StepPerMM[Axis_X]);
    StepperStructure->PositionCount[Axis_Y] = (long)(Position_Y * Planner.StepPerMM[Axis_Y]);
    StepperStructure->PositionCount[Axis_Z] = (long)(Position_Z * Planner.StepPerMM[Axis_Z]);
    StepperStructure->PositionCount[Axis_E] = (long)(Position_E * Planner.StepPerMM[Axis_E]);
}

/**
  * @brief     设置Stepper结构体中某个轴的当前位置参数
  * @param     StepperStructure 步进结构体
  * @param     SingleAxis 目标轴
  * @param     Position 目标轴坐标
  * @retval    无
  */
void Stepper_SetSingleAxisCurPosition(StepperTypedef* StepperStructure,Axis SingleAxis,double Position)
{
    switch(SingleAxis)
    {
        case Axis_X:
        {
            StepperStructure->PositionCount[Axis_X] = Position * Planner.StepPerMM[Axis_X];
            break;
        }
        case Axis_Y:
        {
            StepperStructure->PositionCount[Axis_Y] = Position * Planner.StepPerMM[Axis_Y];
            break;
        }
        case Axis_Z:
        {
            StepperStructure->PositionCount[Axis_Z] = Position * Planner.StepPerMM[Axis_Z];
            break;
        }
        case Axis_E:
        {
            StepperStructure->PositionCount[Axis_E] = Position * Planner.StepPerMM[Axis_E];
            break;
        }
    }
}
