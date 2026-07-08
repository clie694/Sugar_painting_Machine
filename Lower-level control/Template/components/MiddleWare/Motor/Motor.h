#ifndef __MOTOR_H__
#define __MOTOR_H__

#include "GPIO_Motor.h"
#include "GPTimer_MotorPulse.h"
#include "GPTimer_MotorManage.h"
#include "Configuration.h"

void Motor_Init(void);

static inline void Motor_SetDIR(MoterDIRPin Pin,MoterDIRDirection Direction)
{
    MoterGPIO_SetDIR(Pin,Direction);
}

static inline void Motor_SetEN(MoterENPin Pin,FunctionalState State)
{
    MoterGPIO_SetEN(Pin,State);
}

static inline void Motor_EnableAllEN(void)
{
    MoterGPIO_EnableAllEN();
}

static inline void Motor_DisableAllEN(void)
{
    MoterGPIO_DisableAllEN();
}

#endif /*__MOTOR_H__*/
