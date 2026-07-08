#ifndef __TEMPERATURE_H__
#define __TEMPERATURE_H__

#include "ADC_Temperature.h"
#include "GPIO_Heater.h"
#include "GPTimer_Temperature.h"

#include "Configuration.h"
#include "MathLib.h"
#include "ExtendTimer.h"

#include <stdbool.h>

typedef struct TEMPERATURE_T
{
    uint32_t ADCValue;             // 当前ADC值
    uint32_t LastADCValue;         // 上一次ADC值
    bool ADCValueISReady;          // ADC值可读取状态

    double PID_Error;              // PID误差
    double PID_ErrorInt;           // PID误差积分
    bool PID_State;                // PID控制状态

    double TargetTemperature;      // 目标温度
    double CurTemperature;         // 当前温度
    double LastTemperature;        // 上一次温度

    uint32_t FanLastCheckTimer;    // 上一次风扇检查时间
    uint16_t SoftPWM_Heater;       // 加热棒软件PWM
}TemperatureTypedef;

void Temperature_Init(TemperatureTypedef* Temperature);
void Temperature_Handler(TemperatureTypedef* Temperature);
void Temperature_Manage(TemperatureTypedef* Temperature);
void Temperature_CheckFan(TemperatureTypedef* Temperature);

#endif /*__TEMPERATURE_H__*/
