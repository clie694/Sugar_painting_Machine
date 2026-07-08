#include "Init.h"

ExtendTimer_FlagTypedef ExtendFlag;

GCodeBufferTypedef GCodeResolverStructure;     // G代码解析器结构体
StepperTypedef StepperStructure;               // 步进结构体
TemperatureTypedef Temperature;                // 温度结构体

ExtendTimer_TaskTypedef ExtendTimer_Task3000ms;

/**
  * @brief     任务：向上位机每3s发送一次下位机状态
  * @param     无
  * @retval    无
  */
static void Task_3000ms(void* arg)
{
    (void)arg;

    switch(System.SystemState)
    {
        case System_PlatformInit:
        {
            UpComputerSerialPort_Printf("G1001 L1 S0\r\n");
            break;
        }
        case System_TemperatureInit:
        {
            UpComputerSerialPort_Printf("G1001 L1 S1\r\n");
            break;
        }
        case System_Work:
        {
            UpComputerSerialPort_Printf("G1001 L1 S2\r\n");
            break;
        }
        default:
            break;
    }
}

/**
  * @brief     系统初始化函数，在main函数非while程序中调用
  * @param     无
  * @retval    无
  */
void Init(void)
{
    BasicTimer6_RegisterCallback(ExtendTimer_Ticks);
    BasicTimer6_Init();             // 系统时基初始化

    SystemParameter_Init();         // SystemParameter Init

    USART2_Config();                // Test UART，调试时使用

    GCodeResolver_Init(&GCodeResolverStructure);    // GCode Resolver Init

    Stopper_Init(&Stopper);                     // 限位器初始化
    Motor_Init();                               // 电机初始化：Timer、CLK、EN、DIR
    Planner_Init(&Planner);                     // 规划器初始化
    Stepper_Init(&StepperStructure);            // 步进结构体初始化

    Temperature_Init(&Temperature);             // Temperature Manage Init

    // 开启系统任务
    ExtendTimer_SetTask(&ExtendTimer_Task3000ms,3000,Task_3000ms,NULL);
    ExtendTimer_TaskStart(&ExtendTimer_Task3000ms); // 状态发送任务
    UpComputerSerialPort_Printf("G1001 L1 S0\r\n");
}
