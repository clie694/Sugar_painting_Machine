#include "GPIO_Heater.h"

#include "Configuration.h"

#include "driver/gpio.h"

/**
  * @brief     加热棒GPIO初始化，初始化为输出模式
  * @param     无
  * @retval    无
  */
void HeaterGPIO_Init(void)
{
    gpio_config_t GPIOConfig = {0};

    GPIOConfig.pin_bit_mask = 1ULL << HEATER_GPIO;
    GPIOConfig.mode = GPIO_MODE_OUTPUT;
    GPIOConfig.pull_up_en = GPIO_PULLUP_DISABLE;
    GPIOConfig.pull_down_en = GPIO_PULLDOWN_DISABLE;
    GPIOConfig.intr_type = GPIO_INTR_DISABLE;
    gpio_config(&GPIOConfig);
    gpio_set_level(HEATER_GPIO,0);
}

/**
  * @brief     开启加热棒
  * @param     无
  * @retval    无
  */
void HeaterGPIO_Enable(void)
{
    gpio_set_level(HEATER_GPIO,1);
}

/**
  * @brief     关闭加热棒
  * @param     无
  * @retval    无
  */
void HeaterGPIO_Disable(void)
{
    gpio_set_level(HEATER_GPIO,0);
}
