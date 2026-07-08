#ifndef __GPIO_MOTOR_H__
#define __GPIO_MOTOR_H__

#include <stdint.h>

typedef enum
{
    DISABLE = 0,
    ENABLE = 1
}FunctionalState;

typedef enum
{
    EN_X = 0,
    EN_Y,
    EN_Z,
    EN_E
}MoterENPin;

typedef enum
{
    DIR_X = 0,
    DIR_Y,
    DIR_Z,
    DIR_E
}MoterDIRPin;

typedef enum
{
    CLK_X = 0,
    CLK_Y,
    CLK_Z,
    CLK_E
}MoterCLKPin;

typedef enum
{
    Direction_SmallNum = 0,
    Direction_BigNum
}MoterDIRDirection;

void MoterGPIO_DIRInit(void);
void MoterGPIO_SetDIR(MoterDIRPin Pin,MoterDIRDirection Direction);

void MoterGPIO_ENInit(void);
void MoterGPIO_SetEN(MoterENPin Pin,FunctionalState State);
void MoterGPIO_EnableAllEN(void);
void MoterGPIO_DisableAllEN(void);

void MoterGPIO_CLKInit(void);
void MoterGPIO_SetCLKLevel(MoterCLKPin Pin,uint32_t Level);

#define MOTOR_X_CLK_SET()      MoterGPIO_SetCLKLevel(CLK_X,1)
#define MOTOR_X_CLK_RESET()    MoterGPIO_SetCLKLevel(CLK_X,0)
#define MOTOR_Y_CLK_SET()      MoterGPIO_SetCLKLevel(CLK_Y,1)
#define MOTOR_Y_CLK_RESET()    MoterGPIO_SetCLKLevel(CLK_Y,0)
#define MOTOR_Z_CLK_SET()      MoterGPIO_SetCLKLevel(CLK_Z,1)
#define MOTOR_Z_CLK_RESET()    MoterGPIO_SetCLKLevel(CLK_Z,0)
#define MOTOR_E_CLK_SET()      MoterGPIO_SetCLKLevel(CLK_E,1)
#define MOTOR_E_CLK_RESET()    MoterGPIO_SetCLKLevel(CLK_E,0)

#endif /*__GPIO_MOTOR_H__*/
