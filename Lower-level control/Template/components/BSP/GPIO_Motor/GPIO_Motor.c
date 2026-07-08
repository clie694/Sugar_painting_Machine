#include "GPIO_Motor.h"

#include "Configuration.h"

#include "driver/gpio.h"

static const gpio_num_t MoterENGPIOMap[] = {
    MOTOR_X_EN_GPIO,
    MOTOR_Y_EN_GPIO,
    MOTOR_Z_EN_GPIO,
    MOTOR_E_EN_GPIO
};

static const gpio_num_t MoterDIRGPIOMap[] = {
    MOTOR_X_DIR_GPIO,
    MOTOR_Y_DIR_GPIO,
    MOTOR_Z_DIR_GPIO,
    MOTOR_E_DIR_GPIO
};

static const gpio_num_t MoterCLKGPIOMap[] = {
    MOTOR_X_CLK_GPIO,
    MOTOR_Y_CLK_GPIO,
    MOTOR_Z_CLK_GPIO,
    MOTOR_E_CLK_GPIO
};

/**
  * @brief     ESP32-P4 GPIO输出模式初始化
  * @param     GPIOPin 需要初始化的GPIO
  * @retval    无
  */
static void BSP_GPIOOutputInit(gpio_num_t GPIOPin)
{
    gpio_config_t GPIOConfig = {0};

    GPIOConfig.pin_bit_mask = 1ULL << GPIOPin;
    GPIOConfig.mode = GPIO_MODE_OUTPUT;
    GPIOConfig.pull_up_en = GPIO_PULLUP_DISABLE;
    GPIOConfig.pull_down_en = GPIO_PULLDOWN_DISABLE;
    GPIOConfig.intr_type = GPIO_INTR_DISABLE;
    gpio_config(&GPIOConfig);
}

/************************************DIR************************************/

/**
  * @brief     电机XYZE方向引脚初始化，初始化为输出模式
  * @param     无
  * @retval    无
  */
void MoterGPIO_DIRInit(void)
{
    uint8_t i = 0;

    for(i = 0;i < 4;i++)
    {
        BSP_GPIOOutputInit(MoterDIRGPIOMap[i]);
    }
}

/**
  * @brief     设置电机DIR引脚状态
  * @param     Pin 方向引脚
  * @param     Direction 运动方向
  * @retval    无
  */
void MoterGPIO_SetDIR(MoterDIRPin Pin,MoterDIRDirection Direction)
{
    gpio_set_level(MoterDIRGPIOMap[Pin],Direction == Direction_BigNum ? 1 : 0);
}

/************************************EN************************************/

/**
  * @brief     电机XYZE使能引脚初始化，初始化为输出模式
  * @param     无
  * @retval    无
  */
void MoterGPIO_ENInit(void)
{
    uint8_t i = 0;

    for(i = 0;i < 4;i++)
    {
        BSP_GPIOOutputInit(MoterENGPIOMap[i]);
    }
}

/**
  * @brief     设置电机EN引脚状态
  * @param     Pin 使能引脚
  * @param     State 使能状态
  * @retval    无
  */
void MoterGPIO_SetEN(MoterENPin Pin,FunctionalState State)
{
    gpio_set_level(MoterENGPIOMap[Pin],State == ENABLE ? 0 : 1);
}

/**
  * @brief     使能全部电机
  * @param     无
  * @retval    无
  */
void MoterGPIO_EnableAllEN(void)
{
    uint8_t i = 0;

    for(i = 0;i < 4;i++)
    {
        MoterGPIO_SetEN((MoterENPin)i,ENABLE);
    }
}

/**
  * @brief     禁止全部电机
  * @param     无
  * @retval    无
  */
void MoterGPIO_DisableAllEN(void)
{
    uint8_t i = 0;

    for(i = 0;i < 4;i++)
    {
        MoterGPIO_SetEN((MoterENPin)i,DISABLE);
    }
}

/************************************CLK************************************/

/**
  * @brief     电机XYZE脉冲引脚初始化，初始化为输出模式
  * @param     无
  * @retval    无
  */
void MoterGPIO_CLKInit(void)
{
    uint8_t i = 0;

    for(i = 0;i < 4;i++)
    {
        BSP_GPIOOutputInit(MoterCLKGPIOMap[i]);
        gpio_set_level(MoterCLKGPIOMap[i],0);
    }
}

/**
  * @brief     设置电机CLK引脚电平
  * @param     Pin 脉冲引脚
  * @param     Level 输出电平
  * @retval    无
  */
void MoterGPIO_SetCLKLevel(MoterCLKPin Pin,uint32_t Level)
{
    gpio_set_level(MoterCLKGPIOMap[Pin],Level ? 1 : 0);
}
