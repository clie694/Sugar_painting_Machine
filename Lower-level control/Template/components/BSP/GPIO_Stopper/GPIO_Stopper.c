#include "GPIO_Stopper.h"

#include "Configuration.h"

#include "driver/gpio.h"

/**
  * @brief     限位器GPIO输入模式初始化
  * @param     GPIOPin 需要初始化的GPIO
  * @retval    无
  */
static void BSP_StopperInit(gpio_num_t GPIOPin)
{
    gpio_config_t GPIOConfig = {0};

    GPIOConfig.pin_bit_mask = 1ULL << GPIOPin;
    GPIOConfig.mode = GPIO_MODE_INPUT;
    GPIOConfig.pull_up_en = GPIO_PULLUP_ENABLE;
    GPIOConfig.pull_down_en = GPIO_PULLDOWN_DISABLE;
    GPIOConfig.intr_type = GPIO_INTR_DISABLE;
    gpio_config(&GPIOConfig);
}

/*********************************限位器引脚初始化*********************************/

void StopperGPIO_XInit(void)
{
    BSP_StopperInit(STOPPER_X_GPIO);
}

void StopperGPIO_YInit(void)
{
    BSP_StopperInit(STOPPER_Y_GPIO);
}

void StopperGPIO_ZInit(void)
{
    BSP_StopperInit(STOPPER_Z_GPIO);
}

/*********************************获取限位器引脚电平状态*********************************/

uint8_t StopperGPIO_XMinGetState(void)
{
    return (uint8_t)gpio_get_level(STOPPER_X_GPIO);
}

uint8_t StopperGPIO_XMaxGetState(void)
{
    return (uint8_t)gpio_get_level(STOPPER_X_GPIO);
}

uint8_t StopperGPIO_YMinGetState(void)
{
    return (uint8_t)gpio_get_level(STOPPER_Y_GPIO);
}

uint8_t StopperGPIO_YMaxGetState(void)
{
    return (uint8_t)gpio_get_level(STOPPER_Y_GPIO);
}

uint8_t StopperGPIO_ZMinGetState(void)
{
    return (uint8_t)gpio_get_level(STOPPER_Z_GPIO);
}
