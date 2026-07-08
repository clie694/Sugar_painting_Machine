#include "Temperature.h"

#include <math.h>

static volatile uint32_t BSP_TemperaturePendingTick = 0;
static double BSP_TemperatureDTerm = 0.0;

static void BSP_TemperatureTimerCallback(void)
{
    BSP_TemperaturePendingTick++;
}

/**
  * @brief     初始化函数，ADC值可读取状态必须置为否
  * @param     Temperature 温度结构体
  * @retval    无
  */
void Temperature_Init(TemperatureTypedef* Temperature)
{
    /*****ADC*****/
    Timer2_RegisterCallback(BSP_TemperatureTimerCallback);
    Timer2_Init();
    Timer2_Enable();

    /*****ADC*****/
    ADC1_Init();

    /*****Heater*****/
    HeaterGPIO_Init();

    /*****Temperature*****/
    Temperature->ADCValue = 0;
    Temperature->LastADCValue = 0;
    Temperature->ADCValueISReady = false;
#if TEST
    Temperature->TargetTemperature = DEFUALT_TEST_TEMPERATURE;
#else
    Temperature->TargetTemperature = DEFUALT_START_TEMPERATURE;
#endif
    Temperature->CurTemperature = 0.0;
    Temperature->LastTemperature = 0.0;
    Temperature->PID_Error = 0.0;
    Temperature->PID_ErrorInt = 0.0;
    Temperature->PID_State = false;
    Temperature->SoftPWM_Heater = 0;
    Temperature->FanLastCheckTimer = ExtendTimer_GetTicks();

    BSP_TemperaturePendingTick = 0;
    BSP_TemperatureDTerm = 0.0;
}

/**
  * @brief     在1ms中断中调用
  * @param     Temperature 温度结构体
  * @retval    无
  */
void Temperature_Handler(TemperatureTypedef* Temperature)
{
    static uint8_t ADCSampleStep = 0;
    static uint8_t ADCSampleCount = 0;
    static uint32_t TempADCValue = 0;
    static uint16_t PWMCount = 1;
    static uint16_t SoftPWM_Heater = 0;

    if(PWMCount == 0)
    {
        SoftPWM_Heater = Temperature->SoftPWM_Heater;

        if(SoftPWM_Heater > 0)
        {
            HeaterGPIO_Enable();
        }
    }
    if(PWMCount >= SoftPWM_Heater)
    {
        HeaterGPIO_Disable();
    }
    PWMCount++;
    PWMCount &= 0x7f;

    if(ADCSampleStep == 0)
    {
        TempADCValue += ADC1_GetValue() >> 2;
    }
    ADCSampleStep++;
    if(ADCSampleStep >= 8)
    {
        ADCSampleStep = 0;
        ADCSampleCount++;
    }
    if(ADCSampleCount >= 16)
    {
        if(Temperature->ADCValueISReady == false)
        {
            Temperature->ADCValue = TempADCValue;
        }

        ADCSampleCount = 0;
        TempADCValue = 0;
        Temperature->ADCValueISReady = true;
    }
}

/**
  * @brief     ADC转温度函数
  * @param     ADC值
  * @retval    摄氏温度
  */
static double Temperature_ADCToT(uint16_t ADCValue)
{
    double Rntc = 0.0;
    double T = 0.0;

    if(ADCValue >= 4095)
    {
        ADCValue = 4094;
    }
    if(ADCValue == 0)
    {
        ADCValue = 1;
    }

    Rntc = R_REF * ADCValue / (4096 - ADCValue);
    T = 1.0 / ((1.0 / T_25) + (1.0 / B) * logf((float)(Rntc / R_25)));
    return (T - 273.15);
}

/**
  * @brief     在主循环中调用
  * @param     Temperature 温度结构体
  * @retval    无
  */
void Temperature_Manage(TemperatureTypedef* Temperature)
{
    uint16_t ADCValue = 0;
    double PID_Input = 0.0;
    double PID_Output = 0.0;
    double PID_PTerm = 0.0;
    double PID_ITerm = 0.0;
    double PID_DTerm = 0.0;

    while(BSP_TemperaturePendingTick > 0)
    {
        BSP_TemperaturePendingTick--;
        Temperature_Handler(Temperature);
    }

    if(Temperature->ADCValueISReady == false)
    {
        return;
    }

    Temperature->ADCValue = Temperature->ADCValue >> 2;

    if(Temperature->LastADCValue == 0)
    {
        ADCValue = Temperature->ADCValue;
    }
    else
    {
        ADCValue = (Temperature->ADCValue + Temperature->LastADCValue * 7) >> 3;
    }
    Temperature->LastADCValue = Temperature->ADCValue;

    ADCValue = KalmanFilter(ADCValue);
    Temperature->CurTemperature = Temperature_ADCToT(ADCValue);
    Temperature->ADCValueISReady = false;

    PID_Input = Temperature->CurTemperature;
    Temperature->PID_Error = Temperature->TargetTemperature - PID_Input;

    if(Temperature->PID_Error > PID_CONT_RANGE)
    {
        PID_Output = BANG_MAX;
        Temperature->PID_State = false;
        BSP_TemperatureDTerm = 0.0;
    }
    else if((Temperature->PID_Error < -PID_CONT_RANGE) || (Temperature->TargetTemperature == 0))
    {
        PID_Output = BANG_MIN;
        Temperature->PID_State = false;
        BSP_TemperatureDTerm = 0.0;
    }
    else
    {
        if(Temperature->PID_State == false)
        {
            Temperature->PID_State = true;
            Temperature->PID_ErrorInt = 0.0;
            BSP_TemperatureDTerm = 0.0;
        }

        PID_PTerm = KP * Temperature->PID_Error;
        Temperature->PID_ErrorInt += Temperature->PID_Error;
        Temperature->PID_ErrorInt = constrain(Temperature->PID_ErrorInt,PID_ERRORINT_MIN,PID_ERRORINT_MAX);
        PID_ITerm = KI * Temperature->PID_ErrorInt;

        BSP_TemperatureDTerm = (KD * (PID_Input - Temperature->LastTemperature)) * K2 + (K1 * BSP_TemperatureDTerm);
        PID_DTerm = BSP_TemperatureDTerm;
        Temperature->LastTemperature = PID_Input;

        PID_Output = PID_PTerm + PID_ITerm - PID_DTerm;
        PID_Output = constrain(PID_Output,PID_MIN,PID_MAX);
    }

    if((Temperature->CurTemperature > TEMPERATURE_MIN) && (Temperature->CurTemperature < TEMPERATURE_MAX))
    {
        Temperature->SoftPWM_Heater = (uint16_t)PID_Output >> 1;
    }
    else
    {
        Temperature->SoftPWM_Heater = 0;
    }

    if((ExtendTimer_GetTicks() - Temperature->FanLastCheckTimer) >= 2500)
    {
        Temperature->FanLastCheckTimer = ExtendTimer_GetTicks();
        Temperature_CheckFan(Temperature);
    }
}

/**
  * @brief     检查风扇状态
  * @param     Temperature 温度结构体
  * @retval    无
  */
void Temperature_CheckFan(TemperatureTypedef* Temperature)
{
    if(Temperature->CurTemperature > FAN_TEMPERATURE_MIN)
    {
        // 打开风扇
    }
    else
    {
        // 关闭风扇
    }
}
