#include "Stopper.h"
#include "GCode.h"
#include "Stepper.h"
#include "Systemparameter.h"
#include "UART_UpComputer.h"

StopperTypedef Stopper;
extern GCodeBufferTypedef GCodeResolverStructure;
extern StepperTypedef StepperStructure;

/**
  * @brief     限位器结构体初始化函数
  * @param     Stopper 限位器结构体
  * @retval    无
  */
void Stopper_Init(StopperTypedef* Stopper)
{
    uint8_t i = 0;
    uint8_t j = 0;
    double Temp_StepPerMM[] = DEFAULT_STEP_PER_MM;

    StopperGPIO_XInit();
    StopperGPIO_YInit();
    StopperGPIO_ZInit();

    Stopper->HardwareEndStop[Stopper_Min] = true;
    Stopper->HardwareEndStop[Stopper_Max] = true;
    Stopper->SoftwareEndStop[Stopper_Min] = true;
    Stopper->SoftwareEndStop[Stopper_Max] = true;
    Stopper->PlatformCheck = false;

    for(j = 0;j < STOPPER_AXIS;j++)
    {
        Stopper->StepPerMM[j] = Temp_StepPerMM[j];
        Stopper->EndStopHit[j] = false;
        Stopper->EndStopReported[j] = false;
        Stopper->TrigStep[j] = 0;
    }
    for(i = 0;i < STOPPER_NUM;i++)
    {
        Stopper->CurStopperState[i] = false;
        Stopper->LastStopperState[i] = false;
    }

    Stopper->MinPosition[Stopper_X] = STOPPER_MIN_POSITION_X;
    Stopper->MinPosition[Stopper_Y] = STOPPER_MIN_POSITION_Y;
    Stopper->MinPosition[Stopper_Z] = STOPPER_MIN_POSITION_Z;
    Stopper->MaxPosition[Stopper_X] = STOPPER_MAX_POSITION_X;
    Stopper->MaxPosition[Stopper_Y] = STOPPER_MAX_POSITION_Y;
    Stopper->MaxPosition[Stopper_Z] = STOPPER_MAX_POSITION_Z;
}

/**
  * @brief     获取X最小限位状态
  * @param     无
  * @retval    true or false
  */
bool Stopper_GetXMinState(void)
{
    if(StopperGPIO_XMinGetState() == 0)
    {
        return true;
    }
    return false;
}

bool Stopper_GetXMaxState(void)
{
    if(StopperGPIO_XMaxGetState() == 0)
    {
        return true;
    }
    return false;
}

/**
  * @brief     获取Y最小限位状态
  * @param     无
  * @retval    true or false
  */
bool Stopper_GetYMinState(void)
{
    if(StopperGPIO_YMinGetState() == 0)
    {
        return true;
    }
    return false;
}

bool Stopper_GetYMaxState(void)
{
    if(StopperGPIO_YMaxGetState() == 0)
    {
        return true;
    }
    return false;
}

/**
  * @brief     获取Z最小限位状态
  * @param     无
  * @retval    true or false
  */
bool Stopper_GetZMinState(void)
{
    if(StopperGPIO_ZMinGetState() == 0)
    {
        return true;
    }
    return false;
}

/**
  * @brief     软件限位函数
  * @param     Stopper 限位器结构体
  * @param     TargetPosition 目标坐标
  * @retval    无
  */
void Stopper_SoftwareEndStops(StopperTypedef* Stopper,double TargetPosition[3])
{
    if(Stopper->SoftwareEndStop[Stopper_Min] == true)
    {
        if(TargetPosition[Stopper_X] <= Stopper->MinPosition[Stopper_X])
        {
            TargetPosition[Stopper_X] = Stopper->MinPosition[Stopper_X];
        }
        if(TargetPosition[Stopper_Y] <= Stopper->MinPosition[Stopper_Y])
        {
            TargetPosition[Stopper_Y] = Stopper->MinPosition[Stopper_Y];
        }
        if(TargetPosition[Stopper_Z] <= Stopper->MinPosition[Stopper_Z])
        {
            TargetPosition[Stopper_Z] = Stopper->MinPosition[Stopper_Z];
        }
    }
    if(Stopper->SoftwareEndStop[Stopper_Max] == true)
    {
        if(TargetPosition[Stopper_X] >= Stopper->MaxPosition[Stopper_X])
        {
            TargetPosition[Stopper_X] = Stopper->MaxPosition[Stopper_X];
        }
        if(TargetPosition[Stopper_Y] >= Stopper->MaxPosition[Stopper_Y])
        {
            TargetPosition[Stopper_Y] = Stopper->MaxPosition[Stopper_Y];
        }
        if(TargetPosition[Stopper_Z] >= Stopper->MaxPosition[Stopper_Z])
        {
            TargetPosition[Stopper_Z] = Stopper->MaxPosition[Stopper_Z];
        }
    }
}

/**
  * @brief     限位器Hit状态检查函数
  * @param     Stopper 限位器结构体
  * @retval    无
  */
void Stopper_Check(StopperTypedef* Stopper)
{
    if(Stopper->PlatformCheck == false)
    {
        if(Stopper->EndStopHit[Stopper_X] || Stopper->EndStopHit[Stopper_Y] || Stopper->EndStopHit[Stopper_Z])
        {
            System.XYZ.Stop = true;
            Motion_SyncPositionFromStepper(&StepperStructure);
            GCodeResolver_ClearBuffer(&GCodeResolverStructure);

            if((Stopper->EndStopHit[Stopper_X] == true) && (Stopper->EndStopReported[Stopper_X] == false))
            {
                UpComputerSerialPort_Printf("Error:XHit%.2f\r\n",(double)Stopper->TrigStep[Stopper_X] / Stopper->StepPerMM[Stopper_X]);
                Stopper->EndStopReported[Stopper_X] = true;
            }
            if((Stopper->EndStopHit[Stopper_Y] == true) && (Stopper->EndStopReported[Stopper_Y] == false))
            {
                UpComputerSerialPort_Printf("Error:YHit%.2f\r\n",(double)Stopper->TrigStep[Stopper_Y] / Stopper->StepPerMM[Stopper_Y]);
                Stopper->EndStopReported[Stopper_Y] = true;
            }
            if((Stopper->EndStopHit[Stopper_Z] == true) && (Stopper->EndStopReported[Stopper_Z] == false))
            {
                UpComputerSerialPort_Printf("Error:ZHit%.2f\r\n",(double)Stopper->TrigStep[Stopper_Z] / Stopper->StepPerMM[Stopper_Z]);
                Stopper->EndStopReported[Stopper_Z] = true;
            }
        }
    }
}

/**
  * @brief     清除hit状态函数
  * @param     Stopper 限位器结构体
  * @retval    无
  */
void Stopper_ClearEndStopHit(StopperTypedef* Stopper)
{
    uint8_t i = 0;

    for(i = 0;i < STOPPER_AXIS;i++)
    {
        Stopper->EndStopHit[i] = false;
        Stopper->EndStopReported[i] = false;
        Stopper->TrigStep[i] = 0;
    }
}
