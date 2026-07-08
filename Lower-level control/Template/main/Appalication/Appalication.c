#include "Appalication.h"

#include <math.h>

volatile char AxisCode[AXIS_NUM] = {'X', 'Y', 'Z', 'E'};

/**
  * @brief     系统初始化任务：单轴回零
  * @param     SingleAxis 需要回零的轴
  * @retval    无
  */
static void SystemInitTask_SingleAxisGoHome(Axis SingleAxis)
{
    int8_t SingleAxisGoHomeDir = 0;                 // 单轴回零方向
    double SingleAxisGoHomeLength = 0.0;            // 单轴回零距离
    double SingleAxisGoHomeRetractLength = 0.0;     // 单轴回零回退距离
    double SingleAxisGoHomeBackLength = 0.0;        // 单轴回零返回机械原点距离

    // 根据回零轴配置速度、方向、行程、回退距离和返回机械原点距离
    switch(SingleAxis)
    {
        case Axis_X:
            System.XYZ.FeedRate = DEFAULT_AXIS_X_GO_HOME_FEEDRATE;
            SingleAxisGoHomeDir = DEFAULT_AXIS_X_GO_HOME_DIR;
            SingleAxisGoHomeLength = MOTION_RANGE_X;
            SingleAxisGoHomeRetractLength = DEFAULT_AXIS_X_GO_HOME_RATRACT_LENGTH;
            SingleAxisGoHomeBackLength = DEFAULT_AXIS_X_GO_HOME_BACK_LENGTH;
            break;
        case Axis_Y:
            System.XYZ.FeedRate = DEFAULT_AXIS_Y_GO_HOME_FEEDRATE;
            SingleAxisGoHomeDir = DEFAULT_AXIS_Y_GO_HOME_DIR;
            SingleAxisGoHomeLength = MOTION_RANGE_Y;
            SingleAxisGoHomeRetractLength = DEFAULT_AXIS_Y_GO_HOME_RATRACT_LENGTH;
            SingleAxisGoHomeBackLength = DEFAULT_AXIS_Y_GO_HOME_BACK_LENGTH;
            break;
        case Axis_Z:
            System.XYZ.FeedRate = DEFAULT_AXIS_Z_GO_HOME_FEEDRATE;
            SingleAxisGoHomeDir = DEFAULT_AXIS_Z_GO_HOME_DIR;
            SingleAxisGoHomeLength = MOTION_RANGE_Z;
            SingleAxisGoHomeRetractLength = DEFAULT_AXIS_Z_GO_HOME_RATRACT_LENGTH;
            SingleAxisGoHomeBackLength = DEFAULT_AXIS_Z_GO_HOME_BACK_LENGTH;
            break;
        default:
            break;
    }

    /************************************快速触发************************************/
    SetSingleCurPosition(SingleAxis,0.0);
    System.XYZ.TargetPosition[SingleAxis] = 1.5*SingleAxisGoHomeDir*SingleAxisGoHomeLength;
    Planner_BufferLine(&Planner,&System.XYZ.TargetPosition[Axis_X],&System.XYZ.TargetPosition[Axis_Y],&System.XYZ.TargetPosition[Axis_Z],&System.XYZ.TargetPosition[Axis_E],System.XYZ.FeedRate);
    GoHome_RecheckStopper(SingleAxis);
    System.XYZ.TargetPosition[SingleAxis] = 0.0;
    while(Planner_GetBufferNum(&Planner) || StepperStructure.CurrentBlock != NULL)
    {
        OtherTask();
        GoHome_RecheckStopper(SingleAxis);
    }
    if(Stopper.EndStopHit[SingleAxis] == false)
    {
        System.XYZ.Stop = true;
        UpComputerSerialPort_Printf("Error:%cHome\r\n",AxisCode[SingleAxis]);
        return;
    }
    Stopper_ClearEndStopHit(&Stopper);

    /************************************回退************************************/
    SetSingleCurPosition(SingleAxis,0.0);
    System.XYZ.TargetPosition[SingleAxis] = -SingleAxisGoHomeDir*SingleAxisGoHomeRetractLength;
    Planner_BufferLine(&Planner,&System.XYZ.TargetPosition[Axis_X],&System.XYZ.TargetPosition[Axis_Y],&System.XYZ.TargetPosition[Axis_Z],&System.XYZ.TargetPosition[Axis_E],System.XYZ.FeedRate);
    System.XYZ.TargetPosition[SingleAxis] = 0.0;
    while(Planner_GetBufferNum(&Planner) || StepperStructure.CurrentBlock != NULL)
    {
        OtherTask();
    }
    Stopper_ClearEndStopHit(&Stopper);

    /************************************精准定位************************************/
    SetSingleCurPosition(SingleAxis,0.0);
    System.XYZ.TargetPosition[SingleAxis] = 2*SingleAxisGoHomeDir*SingleAxisGoHomeRetractLength;
    System.XYZ.FeedRate /= 3;
    Planner_BufferLine(&Planner,&System.XYZ.TargetPosition[Axis_X],&System.XYZ.TargetPosition[Axis_Y],&System.XYZ.TargetPosition[Axis_Z],&System.XYZ.TargetPosition[Axis_E],System.XYZ.FeedRate);
    GoHome_RecheckStopper(SingleAxis);
    System.XYZ.TargetPosition[SingleAxis] = 0.0;
    while(Planner_GetBufferNum(&Planner) || StepperStructure.CurrentBlock != NULL)
    {
        OtherTask();
        GoHome_RecheckStopper(SingleAxis);
    }
    if(Stopper.EndStopHit[SingleAxis] == false)
    {
        System.XYZ.Stop = true;
        UpComputerSerialPort_Printf("Error:%cHome\r\n",AxisCode[SingleAxis]);
        return;
    }
    Stopper_ClearEndStopHit(&Stopper);

    /************************************返回机械原点************************************/
    SetSingleCurPosition(SingleAxis,0.0);
    System.XYZ.TargetPosition[SingleAxis] = -SingleAxisGoHomeDir*SingleAxisGoHomeBackLength;
    System.XYZ.FeedRate /= 3;
    Planner_BufferLine(&Planner,&System.XYZ.TargetPosition[Axis_X],&System.XYZ.TargetPosition[Axis_Y],&System.XYZ.TargetPosition[Axis_Z],&System.XYZ.TargetPosition[Axis_E],System.XYZ.FeedRate);
    System.XYZ.TargetPosition[SingleAxis] = 0.0;
    while(Planner_GetBufferNum(&Planner) || StepperStructure.CurrentBlock != NULL)
    {
        OtherTask();
    }
    Stopper_ClearEndStopHit(&Stopper);
}

/**
  * @brief     系统初始化任务：平台回零
  * @param     无
  * @retval    无
  */
static void SystemInitTask_GoHome(void)
{
    uint8_t i = 0;

    // 限位器开启平台校验，关闭软件限位，开启硬件限位
    System.XYZ.Stop = false;
    Stopper_ClearEndStopHit(&Stopper);
    Stopper.PlatformCheck = true;
    Stopper.SoftwareEndStop[Stopper_Min] = false;
    Stopper.SoftwareEndStop[Stopper_Max] = false;
    Stopper.HardwareEndStop[Stopper_Min] = true;
    Stopper.HardwareEndStop[Stopper_Max] = true;

    SystemInitTask_SingleAxisGoHome(Axis_Z);    // Z轴回零
    if(System.XYZ.Stop == false)
    {
        SystemInitTask_SingleAxisGoHome(Axis_X);    // X轴回零
    }
    if(System.XYZ.Stop == false)
    {
        SystemInitTask_SingleAxisGoHome(Axis_Y);    // Y轴回零
    }

    if(System.XYZ.Stop == false)
    {
        SetCurPosition(0.0,0.0,0.0,0.0);
        for(i = 0;i < AXIS_NUM;i++)
        {
            System.XYZ.TargetPosition[i] = 0.0;
        }
    }

    // 回零完成后恢复限位器工作模式
    Stopper.PlatformCheck = false;
    Stopper.SoftwareEndStop[Stopper_Min] = true;
    Stopper.SoftwareEndStop[Stopper_Max] = true;
    Stopper.HardwareEndStop[Stopper_Min] = true;
    Stopper.HardwareEndStop[Stopper_Max] = true;

    Motor_DisableAllEN();
}

/**
  * @brief     应用函数，在main函数while中调用
  * @param     无
  * @retval    无
  */
void Appalication(void)
{
#if (!TEST)
    static ExtendTimer_FlagTypedef ExtendTimer_Heater60SWaitFlag = {0};//加热等待定时器
    static uint8_t TemperatureInit_Step = 0;//温度初始化步骤
#endif

    /**************************接收G代码并存入G代码缓冲区**************************/
    if(GCodeResolverStructure.BufferCommandCount < (COMMAND_SIZE-1))
    {
        GCodeResolver_GetCommand(&GCodeResolverStructure);
    }

    /**************************系统状态处理**************************/
    if(System.SystemState == System_PlatformInit)
    {
        SystemInitTask_GoHome();

#if TEST
        {
            System.SystemState = System_Work;
        }
#else
        {
            System.SystemState = System_TemperatureInit;
        }
#endif
    }

#if (!TEST)
    if(System.SystemState == System_TemperatureInit)
    {
        OtherTask();
        if(TemperatureInit_Step == 0)
        {
            if(Temperature.CurTemperature > DEFUALT_START_TEMPERATURE)
            {
                ExtendTimer_FlagStart(&ExtendTimer_Heater60SWaitFlag,60000);
                Temperature.TargetTemperature = DEFUALT_TARGET_TEMPERATURE;
                TemperatureInit_Step = 1;
            }
        }
        if(TemperatureInit_Step == 1)
        {
            if(ExtendTimer_GetFlag(&ExtendTimer_Heater60SWaitFlag))
            {
                System.SystemState = System_Work;
                TemperatureInit_Step = 0;
            }
        }
    }
#endif

    if(System.SystemState == System_Work)
    {
        if(GCodeResolverStructure.BufferCommandCount)
        {
            ProcessCommand();
            if(GCodeResolverStructure.BufferCommandCount)
            {
                GCodeResolverStructure.BufferCommandCount--;
                GCodeResolverStructure.BufferCommandReadIndex = (GCodeResolverStructure.BufferCommandReadIndex+1)%COMMAND_SIZE;
            }
        }

        OtherTask();
    }
}

/**
  * @brief     处理命令，主循环在缓冲区有数据时调用
  * @param     无
  * @retval    无
  */
void ProcessCommand(void)
{
    uint8_t i = 0;

    if(GCodeResolver_SeenGCode(&GCodeResolverStructure,ReadIndex,'G'))
    {
        switch((uint16_t)GCodeResolver_GetDoubleValue(&GCodeResolverStructure))
        {
            case 0:
            case 1:
                if(System.XYZ.Stop)
                {
                    UpComputerSerialPort_Printf("Error:Stop\r\n");
                    return;
                }
                GetCoordinate();
                PrepareMove();
                return;
            case 2:
                if(System.XYZ.Stop)
                {
                    UpComputerSerialPort_Printf("Error:Stop\r\n");
                    return;
                }
                GetArcCoordinate();
                PrepareArcMove(true);
                return;
            case 3:
                if(System.XYZ.Stop)
                {
                    UpComputerSerialPort_Printf("Error:Stop\r\n");
                    return;
                }
                GetArcCoordinate();
                PrepareArcMove(false);
                return;
            case 4:
            case 5:
            case 6:
                UpComputerSerialPort_Printf("ok\r\n");
                break;
            case 28:
            {
                GoHome();
                UpComputerSerialPort_Printf("ok\r\n");
                break;
            }
            case 90:
            {
                System.XYZ.RelativeMode = false;
                UpComputerSerialPort_Printf("ok\r\n");
                break;
            }
            case 91:
            {
                System.XYZ.RelativeMode = true;
                UpComputerSerialPort_Printf("ok\r\n");
                break;
            }
            case 92:
            {
                System.XYZ.IsAxisExist = false;

                for(i = 0;i < AXIS_NUM;i++)
                {
                    if((i != Axis_E) && (GCodeResolver_SeenGCode(&GCodeResolverStructure,ReadIndex,AxisCode[i])))
                    {
                        System.XYZ.IsAxisExist = true;
                        break;
                    }
                }

                if(System.XYZ.IsAxisExist == true)
                {
                    while(Planner_GetBufferNum(&Planner) || StepperStructure.CurrentBlock != NULL)
                    {
                        OtherTask();
                    }
                }

                for(i = 0;i < AXIS_NUM;i++)
                {
                    if(GCodeResolver_SeenGCode(&GCodeResolverStructure,ReadIndex,AxisCode[i]))
                    {
                        System.XYZ.CurrentPosition[i] = GCodeResolver_GetDoubleValue(&GCodeResolverStructure);
                    }
                }
                SetCurPosition(System.XYZ.CurrentPosition[Axis_X],System.XYZ.CurrentPosition[Axis_Y],System.XYZ.CurrentPosition[Axis_Z],System.XYZ.CurrentPosition[Axis_E]);

                UpComputerSerialPort_Printf("ok\r\n");
                break;
            }
            case 1001:
            {
                if(GCodeResolver_SeenGCode(&GCodeResolverStructure,ReadIndex,'U') == true)
                {
                    switch((uint16_t)GCodeResolver_GetLongValue(&GCodeResolverStructure))
                    {
                        case HANDSHAKE:
                        {
                            break;
                        }
                        case MOVEMENT:
                        {
                            if(GCodeResolver_SeenGCode(&GCodeResolverStructure,ReadIndex,'M') == true)
                            {
                                if((uint16_t)GCodeResolver_GetLongValue(&GCodeResolverStructure) == 0)
                                {
                                    System.XYZ.TargetPosition[Axis_X] = DISCHARGE_POSITION_X;
                                    System.XYZ.TargetPosition[Axis_Y] = DISCHARGE_POSITION_Y;
                                    Planner_BufferLine(&Planner,&System.XYZ.TargetPosition[Axis_X],&System.XYZ.TargetPosition[Axis_Y],&System.XYZ.TargetPosition[Axis_Z],&System.XYZ.TargetPosition[Axis_E],DISCHARGE_FEEDRATE_XY);
                                    while(Planner_GetBufferNum(&Planner) || StepperStructure.CurrentBlock != NULL)
                                    {
                                        OtherTask();
                                    }
                                    SetCurPosition(System.XYZ.TargetPosition[Axis_X],System.XYZ.TargetPosition[Axis_Y],System.XYZ.TargetPosition[Axis_Z],System.XYZ.TargetPosition[Axis_E]);

                                    System.XYZ.TargetPosition[Axis_Z] = DISCHARGE_POSITION_Z;
                                    Planner_BufferLine(&Planner,&System.XYZ.TargetPosition[Axis_X],&System.XYZ.TargetPosition[Axis_Y],&System.XYZ.TargetPosition[Axis_Z],&System.XYZ.TargetPosition[Axis_E],DISCHARGE_FEEDRATE_Z);
                                    while(Planner_GetBufferNum(&Planner) || StepperStructure.CurrentBlock != NULL)
                                    {
                                        OtherTask();
                                    }
                                    SetCurPosition(System.XYZ.TargetPosition[Axis_X],System.XYZ.TargetPosition[Axis_Y],System.XYZ.TargetPosition[Axis_Z],System.XYZ.TargetPosition[Axis_E]);

                                    System.XYZ.TargetPosition[Axis_E] = DISCHARGE_POSITION_E;
                                    Planner_BufferLine(&Planner,&System.XYZ.TargetPosition[Axis_X],&System.XYZ.TargetPosition[Axis_Y],&System.XYZ.TargetPosition[Axis_Z],&System.XYZ.TargetPosition[Axis_E],DISCHARGE_FEEDRATE_E);
                                    while(Planner_GetBufferNum(&Planner) || StepperStructure.CurrentBlock != NULL)
                                    {
                                        OtherTask();
                                    }
                                    SetCurPosition(System.XYZ.TargetPosition[Axis_X],System.XYZ.TargetPosition[Axis_Y],System.XYZ.TargetPosition[Axis_Z],System.XYZ.TargetPosition[Axis_E]);

                                    UpComputerSerialPort_Printf("ok\r\n");
                                }
                                else if((uint16_t)GCodeResolver_GetLongValue(&GCodeResolverStructure) == 1)
                                {
                                    while(Planner_GetBufferNum(&Planner) || StepperStructure.CurrentBlock != NULL)
                                    {
                                        OtherTask();
                                    }
                                    System.XYZ.Stop = false;
                                    Stopper_ClearEndStopHit(&Stopper);
                                    SystemInitTask_GoHome();
                                }
                            }
                            break;
                        }
                        default:
                            break;
                    }
                }
                break;
            }
            case 1002:
            {
                G1002_Task();
                break;
            }
            default:
            {
                UpComputerSerialPort_Printf("ok\r\n");
                break;
            }
        }
    }
    else if(GCodeResolver_SeenGCode(&GCodeResolverStructure,ReadIndex,'M'))
    {
        switch((uint16_t)GCodeResolver_GetDoubleValue(&GCodeResolverStructure))
        {
            case 999:
            {
                Motion_SyncPositionFromStepper(&StepperStructure);
                Stopper_ClearEndStopHit(&Stopper);
                System.XYZ.Stop = false;
                UpComputerSerialPort_Printf("ok\r\n");
                break;
            }
            default:
            {
                UpComputerSerialPort_Printf("ok\r\n");
                break;
            }
        }
    }
}

/**
  * @brief     G0/G1：直线补差获取坐标
  * @param     无
  * @retval    无
  */
void GetCoordinate(void)
{
    uint8_t i = 0;

    for(i = 0;i < AXIS_NUM;i++)
    {
        if(GCodeResolver_SeenGCode(&GCodeResolverStructure,ReadIndex,AxisCode[i]))
        {
            System.XYZ.TargetPosition[i] =
            GCodeResolver_GetDoubleValue(&GCodeResolverStructure)+(System.XYZ.RelativeMode || System.XYZ.AxisRelativeMode[i])*System.XYZ.CurrentPosition[i];

            if((System.XYZ.RelativeMode == false)|| (System.XYZ.AxisRelativeMode[i] == false))
            {
                if(AxisCode[i] == 'E')
                {
                    System.XYZ.TargetPosition[i] += DISCHARGE_POSITION_E;
                }
            }
        }
        else
        {
            System.XYZ.TargetPosition[i] = System.XYZ.CurrentPosition[i];
        }
    }

    if(GCodeResolver_SeenGCode(&GCodeResolverStructure,ReadIndex,'F'))
    {
        System.XYZ.NextFeedRate = GCodeResolver_GetDoubleValue(&GCodeResolverStructure);

        if(System.XYZ.NextFeedRate > 0.0)
        {
            System.XYZ.FeedRate = System.XYZ.NextFeedRate;
        }
    }
}

/**
  * @brief     G0/G1：直线补差预运动
  * @param     无
  * @retval    无
  */
void PrepareMove(void)
{
    uint8_t i = 0;

    Stopper_SoftwareEndStops(&Stopper,System.XYZ.TargetPosition);

    if((System.XYZ.TargetPosition[Axis_X] == System.XYZ.CurrentPosition[Axis_X]) && (System.XYZ.TargetPosition[Axis_Y] == System.XYZ.CurrentPosition[Axis_Y]))
    {
        Planner_BufferLine(&Planner,&System.XYZ.TargetPosition[Axis_X],&System.XYZ.TargetPosition[Axis_Y],&System.XYZ.TargetPosition[Axis_Z],&System.XYZ.TargetPosition[Axis_E],System.XYZ.FeedRate);
    }
    else
    {
        Planner_BufferLine(&Planner,&System.XYZ.TargetPosition[Axis_X],&System.XYZ.TargetPosition[Axis_Y],&System.XYZ.TargetPosition[Axis_Z],&System.XYZ.TargetPosition[Axis_E],System.XYZ.FeedRate*System.XYZ.FeedRateMultiply/100);
    }
    for(i = 0;i < AXIS_NUM;i++)
    {
        System.XYZ.CurrentPosition[i] = System.XYZ.TargetPosition[i];
    }
}

/**
  * @brief     G2/G3：圆弧补差获取坐标
  * @param     无
  * @retval    无
  */
void GetArcCoordinate(void)
{
    GetCoordinate();
    if(GCodeResolver_SeenGCode(&GCodeResolverStructure,ReadIndex,'I'))
    {
        System.XYZ.Offset[0] = GCodeResolver_GetDoubleValue(&GCodeResolverStructure);
    }
    else
    {
        System.XYZ.Offset[0] = 0.0;
    }
    if(GCodeResolver_SeenGCode(&GCodeResolverStructure,ReadIndex,'J'))
    {
        System.XYZ.Offset[1] = GCodeResolver_GetDoubleValue(&GCodeResolverStructure);
    }
    else
    {
        System.XYZ.Offset[1] = 0.0;
    }
}

/**
  * @brief     G2/G3：圆弧补差预运动
  * @param     IsClockWise 是否顺时针
  * @retval    无
  */
void PrepareArcMove(bool IsClockWise)
{
    uint8_t i = 0;
    double R = 0.0;
    R = hypot(System.XYZ.Offset[0],System.XYZ.Offset[1]);

    Planner_DrawArc(&Planner,System.XYZ.CurrentPosition,System.XYZ.TargetPosition,
    System.XYZ.Offset,Axis_X,Axis_Y,Axis_Z,Axis_E,
    System.XYZ.FeedRate*System.XYZ.FeedRateMultiply/100,R,IsClockWise);

    for(i = 0;i < AXIS_NUM;i++)
    {
        System.XYZ.CurrentPosition[i] = System.XYZ.TargetPosition[i];
    }
}

/**
  * @brief     设置XYZE当前坐标
  * @param     Position_X X轴坐标
  * @param     Position_Y Y轴坐标
  * @param     Position_Z Z轴坐标
  * @param     Position_E E轴坐标
  * @retval    无
  */
void SetCurPosition(double Position_X,double Position_Y,double Position_Z,double Position_E)
{
    System.XYZ.CurrentPosition[Axis_X] = Position_X;
    System.XYZ.CurrentPosition[Axis_Y] = Position_Y;
    System.XYZ.CurrentPosition[Axis_Z] = Position_Z;
    System.XYZ.CurrentPosition[Axis_E] = Position_E;

    Planner_SetCurPosition(&Planner,Position_X,Position_Y,Position_Z,Position_E);
    Stepper_SetCurPosition(&StepperStructure,Position_X,Position_Y,Position_Z,Position_E);
}

/**
  * @brief     设置某个轴的当前坐标
  * @param     SingleAxis 目标轴
  * @param     Position 目标轴坐标
  * @retval    无
  */
void SetSingleCurPosition(Axis SingleAxis,double Position)
{
    switch(SingleAxis)
    {
        case Axis_X:
            System.XYZ.CurrentPosition[Axis_X] = Position;
            break;
        case Axis_Y:
            System.XYZ.CurrentPosition[Axis_Y] = Position;
            break;
        case Axis_Z:
            System.XYZ.CurrentPosition[Axis_Z] = Position;
            break;
        case Axis_E:
            System.XYZ.CurrentPosition[Axis_E] = Position;
            break;
    }
    Planner_SetSingleAxisCurPosition(&Planner,SingleAxis,Position);
    Stepper_SetSingleAxisCurPosition(&StepperStructure,SingleAxis,Position);
}

/**
  * @brief     G28回零触发限位后停止当前运动
  * @param     无
  * @retval    无
  */
static void GoHome_StopCurrentMove(void)
{
    if(StepperStructure.CurrentBlock != NULL)
    {
        StepperStructure.CompletedCount = StepperStructure.CurrentBlock->BaseStep;
        StepperStructure.CurrentBlock = NULL;
        Planner_MoveBufferTail(&Planner);
    }
    else
    {
        Planner_ClearBuffer(&Planner);
    }
}

/**
  * @brief     G28回零过程中重复检查限位器状态
  * @param     SingleAxis 正在回零的轴
  * @retval    无
  */
void GoHome_RecheckStopper(Axis SingleAxis)
{
    switch(SingleAxis)
    {
        case Axis_X:
        {
            Stopper.CurStopperState[Stopper_XMin] = Stopper_GetXMinState();
            if(Stopper.CurStopperState[Stopper_XMin] == true)
            {
                Stopper.EndStopHit[Stopper_X] = true;
                Stopper.TrigStep[Stopper_X] = StepperStructure.PositionCount[Axis_X];
                GoHome_StopCurrentMove();
            }
            break;
        }
        case Axis_Y:
        {
            Stopper.CurStopperState[Stopper_YMin] = Stopper_GetYMinState();
            if(Stopper.CurStopperState[Stopper_YMin] == true)
            {
                Stopper.EndStopHit[Stopper_Y] = true;
                Stopper.TrigStep[Stopper_Y] = StepperStructure.PositionCount[Axis_Y];
                GoHome_StopCurrentMove();
            }
            break;
        }
        case Axis_Z:
        {
            Stopper.CurStopperState[Stopper_ZMin] = Stopper_GetZMinState();
            if(Stopper.CurStopperState[Stopper_ZMin] == true)
            {
                Stopper.EndStopHit[Stopper_Z] = true;
                Stopper.TrigStep[Stopper_Z] = StepperStructure.PositionCount[Axis_Z];
                GoHome_StopCurrentMove();
            }
            break;
        }
        default:
            break;
    }
}

/**
  * @brief     单轴回零函数
  * @param     SingleAxis 需要回零的轴
  * @retval    无
  */
void SingleAxisGoHome(Axis SingleAxis)
{
    int8_t SingleAxisGoHomeDir = 0;
    double SingleAxisGoHomeLength = 0.0;
    double SingleAxisGoHomeRetractLength = 0.0;
    double SingleAxisGoHomeBackLength = 0.0;

    switch(SingleAxis)
    {
        case Axis_X:
            System.XYZ.FeedRate = DEFAULT_AXIS_X_GO_HOME_FEEDRATE;
            SingleAxisGoHomeDir = DEFAULT_AXIS_X_GO_HOME_DIR;
            SingleAxisGoHomeLength = MOTION_RANGE_X;
            SingleAxisGoHomeRetractLength = DEFAULT_AXIS_X_GO_HOME_RATRACT_LENGTH;
            SingleAxisGoHomeBackLength = DEFAULT_AXIS_X_GO_HOME_BACK_LENGTH;
            break;
        case Axis_Y:
            System.XYZ.FeedRate = DEFAULT_AXIS_Y_GO_HOME_FEEDRATE;
            SingleAxisGoHomeDir = DEFAULT_AXIS_Y_GO_HOME_DIR;
            SingleAxisGoHomeLength = MOTION_RANGE_Y;
            SingleAxisGoHomeRetractLength = DEFAULT_AXIS_Y_GO_HOME_RATRACT_LENGTH;
            SingleAxisGoHomeBackLength = DEFAULT_AXIS_Y_GO_HOME_BACK_LENGTH;
            break;
        case Axis_Z:
            System.XYZ.FeedRate = DEFAULT_AXIS_Z_GO_HOME_FEEDRATE;
            SingleAxisGoHomeDir = DEFAULT_AXIS_Z_GO_HOME_DIR;
            SingleAxisGoHomeLength = MOTION_RANGE_Z;
            SingleAxisGoHomeRetractLength = DEFAULT_AXIS_Z_GO_HOME_RATRACT_LENGTH;
            SingleAxisGoHomeBackLength = DEFAULT_AXIS_Z_GO_HOME_BACK_LENGTH;
            break;
        default:
            break;
    }

    System.XYZ.CurrentPosition[SingleAxis] = 0.0;
    SetCurPosition(System.XYZ.CurrentPosition[Axis_X],System.XYZ.CurrentPosition[Axis_Y],System.XYZ.CurrentPosition[Axis_Z],System.XYZ.CurrentPosition[Axis_E]);
    System.XYZ.TargetPosition[SingleAxis] = 1.5*SingleAxisGoHomeDir*SingleAxisGoHomeLength;
    Planner_BufferLine(&Planner,&System.XYZ.TargetPosition[Axis_X],&System.XYZ.TargetPosition[Axis_Y],&System.XYZ.TargetPosition[Axis_Z],&System.XYZ.TargetPosition[Axis_E],System.XYZ.FeedRate);
    GoHome_RecheckStopper(SingleAxis);
    System.XYZ.TargetPosition[SingleAxis] = 0.0;
    while(Planner_GetBufferNum(&Planner) || StepperStructure.CurrentBlock != NULL)
    {
        OtherTask();
        GoHome_RecheckStopper(SingleAxis);
    }
    if(Stopper.EndStopHit[SingleAxis] == false)
    {
        System.XYZ.Stop = true;
        UpComputerSerialPort_Printf("Error:%cHome\r\n",AxisCode[SingleAxis]);
        return;
    }
    Stopper_ClearEndStopHit(&Stopper);

    System.XYZ.CurrentPosition[SingleAxis] = 0.0;
    SetCurPosition(System.XYZ.CurrentPosition[Axis_X],System.XYZ.CurrentPosition[Axis_Y],System.XYZ.CurrentPosition[Axis_Z],System.XYZ.CurrentPosition[Axis_E]);
    System.XYZ.TargetPosition[SingleAxis] = -SingleAxisGoHomeDir*SingleAxisGoHomeRetractLength;
    Planner_BufferLine(&Planner,&System.XYZ.TargetPosition[Axis_X],&System.XYZ.TargetPosition[Axis_Y],&System.XYZ.TargetPosition[Axis_Z],&System.XYZ.TargetPosition[Axis_E],System.XYZ.FeedRate);
    System.XYZ.TargetPosition[SingleAxis] = 0.0;
    while(Planner_GetBufferNum(&Planner) || StepperStructure.CurrentBlock != NULL)
    {
        OtherTask();
    }
    Stopper_ClearEndStopHit(&Stopper);

    System.XYZ.CurrentPosition[SingleAxis] = 0.0;
    SetCurPosition(System.XYZ.CurrentPosition[Axis_X],System.XYZ.CurrentPosition[Axis_Y],System.XYZ.CurrentPosition[Axis_Z],System.XYZ.CurrentPosition[Axis_E]);
    System.XYZ.TargetPosition[SingleAxis] = 2*SingleAxisGoHomeDir*SingleAxisGoHomeRetractLength;
    System.XYZ.FeedRate /= 3;
    Planner_BufferLine(&Planner,&System.XYZ.TargetPosition[Axis_X],&System.XYZ.TargetPosition[Axis_Y],&System.XYZ.TargetPosition[Axis_Z],&System.XYZ.TargetPosition[Axis_E],System.XYZ.FeedRate);
    GoHome_RecheckStopper(SingleAxis);
    System.XYZ.TargetPosition[SingleAxis] = 0.0;
    while(Planner_GetBufferNum(&Planner) || StepperStructure.CurrentBlock != NULL)
    {
        OtherTask();
        GoHome_RecheckStopper(SingleAxis);
    }
    if(Stopper.EndStopHit[SingleAxis] == false)
    {
        System.XYZ.Stop = true;
        UpComputerSerialPort_Printf("Error:%cHome\r\n",AxisCode[SingleAxis]);
        return;
    }
    Stopper_ClearEndStopHit(&Stopper);

    System.XYZ.CurrentPosition[SingleAxis] = 0.0;
    SetCurPosition(System.XYZ.CurrentPosition[Axis_X],System.XYZ.CurrentPosition[Axis_Y],System.XYZ.CurrentPosition[Axis_Z],System.XYZ.CurrentPosition[Axis_E]);
    System.XYZ.TargetPosition[SingleAxis] = -SingleAxisGoHomeDir*SingleAxisGoHomeBackLength;
    System.XYZ.FeedRate /= 3;
    Planner_BufferLine(&Planner,&System.XYZ.TargetPosition[Axis_X],&System.XYZ.TargetPosition[Axis_Y],&System.XYZ.TargetPosition[Axis_Z],&System.XYZ.TargetPosition[Axis_E],System.XYZ.FeedRate);
    System.XYZ.TargetPosition[SingleAxis] = 0.0;
    while(Planner_GetBufferNum(&Planner) || StepperStructure.CurrentBlock != NULL)
    {
        OtherTask();
    }
    Stopper_ClearEndStopHit(&Stopper);

    SetSingleCurPosition(SingleAxis,0.0);
    System.XYZ.TargetPosition[SingleAxis] = 0.0;
    System.XYZ.FeedRate = 0;
}

/**
  * @brief     G28：回零函数
  * @param     无
  * @retval    无
  */
void GoHome(void)
{
    uint8_t i = 0;

    double SaveFeedRate = 0.0;
    double SaveFeedRateMultiply = 0.0;

    bool ISAllAxisGoHome = true;

    SaveFeedRate = System.XYZ.FeedRate;
    SaveFeedRateMultiply = System.XYZ.FeedRateMultiply;

    System.XYZ.Stop = false;
    Stopper_ClearEndStopHit(&Stopper);

    while(Planner_GetBufferNum(&Planner) || StepperStructure.CurrentBlock != NULL)
    {
        OtherTask();
    }

    for(i = 0;i < AXIS_NUM;i++)
    {
        System.XYZ.BeforeGoHomePosition[i] = System.XYZ.CurrentPosition[i];
    }

    System.XYZ.FeedRateMultiply = DEFAULT_FEEDRATE_MULTIPLY;
    System.XYZ.FeedRate = 0;

    Stopper.PlatformCheck = true;
    Stopper.SoftwareEndStop[Stopper_Min] = false;
    Stopper.SoftwareEndStop[Stopper_Max] = false;
    Stopper.HardwareEndStop[Stopper_Min] = true;
    Stopper.HardwareEndStop[Stopper_Max] = true;

    if(GCodeResolver_SeenGCode(&GCodeResolverStructure,ReadIndex,AxisCode[0])
        || GCodeResolver_SeenGCode(&GCodeResolverStructure,ReadIndex,AxisCode[1])
        || GCodeResolver_SeenGCode(&GCodeResolverStructure,ReadIndex,AxisCode[2]))
    {
        ISAllAxisGoHome = false;
    }

    if((ISAllAxisGoHome == true) || GCodeResolver_SeenGCode(&GCodeResolverStructure,ReadIndex,'Z'))
    {
        SingleAxisGoHome(Axis_Z);
    }
    if((System.XYZ.Stop == false) && ((ISAllAxisGoHome == true) || GCodeResolver_SeenGCode(&GCodeResolverStructure,ReadIndex,'X')))
    {
        SingleAxisGoHome(Axis_X);
    }
    if((System.XYZ.Stop == false) && ((ISAllAxisGoHome == true) || GCodeResolver_SeenGCode(&GCodeResolverStructure,ReadIndex,'Y')))
    {
        SingleAxisGoHome(Axis_Y);
    }

    if((System.XYZ.Stop == false) && GCodeResolver_SeenGCode(&GCodeResolverStructure,ReadIndex,'Z'))
    {
        System.XYZ.GoHomeAddLength[Axis_Z] = GCodeResolver_GetDoubleValue(&GCodeResolverStructure);
        SetSingleCurPosition(Axis_Z,System.XYZ.GoHomeAddLength[Axis_Z]);
        Stopper.MinPosition[Stopper_Z] = STOPPER_MIN_POSITION_Z + System.XYZ.GoHomeAddLength[Axis_Z];
        Stopper.MaxPosition[Stopper_Z] = STOPPER_MAX_POSITION_Z + System.XYZ.GoHomeAddLength[Axis_Z];
    }
    if((System.XYZ.Stop == false) && GCodeResolver_SeenGCode(&GCodeResolverStructure,ReadIndex,'X'))
    {
        System.XYZ.GoHomeAddLength[Axis_X] = GCodeResolver_GetDoubleValue(&GCodeResolverStructure);
        SetSingleCurPosition(Axis_X,System.XYZ.GoHomeAddLength[Axis_X]);
        Stopper.MinPosition[Stopper_X] = STOPPER_MIN_POSITION_X + System.XYZ.GoHomeAddLength[Axis_X];
        Stopper.MaxPosition[Stopper_X] = STOPPER_MAX_POSITION_X + System.XYZ.GoHomeAddLength[Axis_X];
    }
    if((System.XYZ.Stop == false) && GCodeResolver_SeenGCode(&GCodeResolverStructure,ReadIndex,'Y'))
    {
        System.XYZ.GoHomeAddLength[Axis_Y] = GCodeResolver_GetDoubleValue(&GCodeResolverStructure);
        SetSingleCurPosition(Axis_Y,System.XYZ.GoHomeAddLength[Axis_Y]);
        Stopper.MinPosition[Stopper_Y] = STOPPER_MIN_POSITION_Y + System.XYZ.GoHomeAddLength[Axis_Y];
        Stopper.MaxPosition[Stopper_Y] = STOPPER_MAX_POSITION_Y + System.XYZ.GoHomeAddLength[Axis_Y];
    }

    System.XYZ.FeedRate = SaveFeedRate;
    System.XYZ.FeedRateMultiply = SaveFeedRateMultiply;
    Stopper.PlatformCheck = false;
    Stopper.SoftwareEndStop[Stopper_Min] = true;
    Stopper.SoftwareEndStop[Stopper_Max] = true;
    Stopper.HardwareEndStop[Stopper_Min] = true;
    Stopper.HardwareEndStop[Stopper_Max] = true;
    Stopper_ClearEndStopHit(&Stopper);
}

/**
  * @brief     G1002：以固定速度回到回零前的位置
  * @param     无
  * @retval    无
  */
void G1002_Task(void)
{
    uint8_t i = 0;
    double FeedRate = 0.0;

    FeedRate = DEFAULT_BEFORE_GO_HOME_FEEDRATE;
    for(i = 0;i < AXIS_NUM;i++)
    {
        System.XYZ.TargetPosition[i] = System.XYZ.BeforeGoHomePosition[i];
    }
    Planner_BufferLine(&Planner,&System.XYZ.TargetPosition[Axis_X],&System.XYZ.TargetPosition[Axis_Y],&System.XYZ.TargetPosition[Axis_Z],&System.XYZ.TargetPosition[Axis_E],FeedRate);
    while(Planner_GetBufferNum(&Planner) || StepperStructure.CurrentBlock != NULL)
    {
        OtherTask();
    }
    for(i = 0;i < AXIS_NUM;i++)
    {
        System.XYZ.CurrentPosition[i] = System.XYZ.TargetPosition[i];
    }
}

/**
  * @brief     其他任务，包括限位检查、温度管理和扩展定时任务
  * @param     无
  * @retval    无
  */
void OtherTask(void)
{
    Stopper_Check(&Stopper);
    Temperature_Manage(&Temperature);
    ExtendTimer_TaskLoop();
}
