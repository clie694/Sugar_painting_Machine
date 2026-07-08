#include "Motor.h"

/**
  * @brief     电机初始化，初始化CLK、DIR、EN和相关定时器
  * @param     无
  * @retval    无
  */
void Motor_Init(void)
{
    MoterGPIO_DIRInit();
    MoterGPIO_ENInit();
    MoterGPIO_CLKInit();

    BasicTimer7_Init();
    BasicTimer7_Disable();

    Timer1_Init();
    Timer1_Disable();

    MoterGPIO_DisableAllEN();
    MoterGPIO_SetDIR(DIR_X,Direction_SmallNum);
    MoterGPIO_SetDIR(DIR_Y,Direction_SmallNum);
    MoterGPIO_SetDIR(DIR_Z,Direction_SmallNum);
    MoterGPIO_SetDIR(DIR_E,Direction_SmallNum);
    MOTOR_X_CLK_RESET();
    MOTOR_Y_CLK_RESET();
    MOTOR_Z_CLK_RESET();
    MOTOR_E_CLK_RESET();
}
