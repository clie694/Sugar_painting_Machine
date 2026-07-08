#include "ADC_Temperature.h"

#include "Configuration.h"

#include "esp_adc/adc_oneshot.h"
#include "esp_check.h"

#define ADC_LAVERAGE_THRESHOLD (50)
#define ADC_LAVERAGE_COUNT (12)

static adc_oneshot_unit_handle_t BSP_ADC1Handle = NULL;
static adc_channel_t BSP_ADC1Channel = ADC_CHANNEL_0;

static uint16_t BSP_ADC1ReadRaw(void)
{
    int RawData = 0;

    if(BSP_ADC1Handle == NULL)
    {
        return 0;
    }

    ESP_ERROR_CHECK(adc_oneshot_read(BSP_ADC1Handle,BSP_ADC1Channel,&RawData));

    if(RawData < 0)
    {
        RawData = 0;
    }
    if(RawData > 4095)
    {
        RawData = 4095;
    }
    return (uint16_t)RawData;
}

/**
  * @brief     温度ADC初始化
  * @param     无
  * @retval    无
  */
void ADC1_Init(void)
{
    adc_unit_t ADCUnit = ADC_UNIT_1;
    adc_channel_t ADCChannel = ADC_CHANNEL_0;
    adc_oneshot_unit_init_cfg_t ADCUnitConfig = {0};
    adc_oneshot_chan_cfg_t ADCChannelConfig = {
        .atten = ADC_ATTEN_DB_12,
        .bitwidth = ADC_BITWIDTH_12,
    };

    if(BSP_ADC1Handle != NULL)
    {
        return;
    }

    ESP_ERROR_CHECK(adc_oneshot_io_to_channel(TEMPERATURE_ADC_GPIO,&ADCUnit,&ADCChannel));

    ADCUnitConfig.unit_id = ADCUnit;
    ADCUnitConfig.ulp_mode = ADC_ULP_MODE_DISABLE;

    ESP_ERROR_CHECK(adc_oneshot_new_unit(&ADCUnitConfig,&BSP_ADC1Handle));
    ESP_ERROR_CHECK(adc_oneshot_config_channel(BSP_ADC1Handle,ADCChannel,&ADCChannelConfig));

    BSP_ADC1Channel = ADCChannel;
}

uint16_t middleValueFilter(void)
{
    return ADC1_GetValue();
}

uint16_t LAverageFilter(void)
{
    uint16_t DataBuffer[ADC_LAVERAGE_COUNT] = {0};
    uint16_t SampleData = 0;
    uint32_t Sum = 0;
    uint16_t RetryCount = 0;
    uint8_t i = 0;

    DataBuffer[0] = ADC1_GetValue();

    for(i = 1;i < ADC_LAVERAGE_COUNT;i++)
    {
        SampleData = ADC1_GetValue();
        if((SampleData > DataBuffer[i - 1] && (SampleData - DataBuffer[i - 1]) > ADC_LAVERAGE_THRESHOLD)
        || (DataBuffer[i - 1] > SampleData && (DataBuffer[i - 1] - SampleData) > ADC_LAVERAGE_THRESHOLD))
        {
            RetryCount++;
            if(RetryCount > (ADC_LAVERAGE_COUNT * 4))
            {
                DataBuffer[i] = SampleData;
                continue;
            }
            i--;
            continue;
        }
        DataBuffer[i] = SampleData;
    }

    for(i = 0;i < ADC_LAVERAGE_COUNT;i++)
    {
        Sum += DataBuffer[i];
    }

    return (uint16_t)(Sum / ADC_LAVERAGE_COUNT);
}

/**
  * @brief     卡尔曼滤波
  * @param     inData 输入ADC值
  * @retval    滤波后的ADC值
  */
uint16_t KalmanFilter(uint16_t inData)
{
    static double PrevData = 0.0;
    static double p = 10.0;
    static double q = 0.001;
    static double r = 0.001;
    static double kGain = 0.0;

    p = p + q;
    kGain = p / (p + r);
    inData = (uint16_t)(PrevData + (kGain * (inData - PrevData)));
    p = (1.0 - kGain) * p;
    PrevData = inData;
    return inData;
}

uint16_t test_temp(void)
{
    return ADC1_GetValue();
}

uint16_t middlevalue(uint16_t value)
{
    return value;
}

/**
  * @brief     获取温度ADC值
  * @param     无
  * @retval    ADC值
  */
uint16_t ADC1_GetValue(void)
{
    return BSP_ADC1ReadRaw();
}
