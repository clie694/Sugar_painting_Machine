#include "GPTimer_Temperature.h"

#include "Configuration.h"

#include "driver/gptimer.h"
#include "esp_check.h"

static gptimer_handle_t BSP_Timer2Handle = NULL;
static void (*BSP_Timer2Callback)(void) = NULL;

static void BSP_Timer2Start(void)
{
    esp_err_t Result = gptimer_start(BSP_Timer2Handle);

    if((Result != ESP_OK) && (Result != ESP_ERR_INVALID_STATE))
    {
        ESP_ERROR_CHECK(Result);
    }
}

static void BSP_Timer2Stop(void)
{
    esp_err_t Result = gptimer_stop(BSP_Timer2Handle);

    if((Result != ESP_OK) && (Result != ESP_ERR_INVALID_STATE))
    {
        ESP_ERROR_CHECK(Result);
    }
}

static bool BSP_Timer2AlarmCallback(gptimer_handle_t timer,const gptimer_alarm_event_data_t* edata,void* user_ctx)
{
    (void)timer;
    (void)edata;
    (void)user_ctx;

    if(BSP_Timer2Callback != NULL)
    {
        BSP_Timer2Callback();
    }
    return false;
}

void Timer2_RegisterCallback(void (*Callback)(void))
{
    BSP_Timer2Callback = Callback;
}

/**
  * @brief     温度采样定时器初始化
  * @param     无
  * @retval    无
  */
void Timer2_Init(void)
{
    gptimer_config_t GPTimerConfig = {
        .clk_src = GPTIMER_CLK_SRC_DEFAULT,
        .direction = GPTIMER_COUNT_UP,
        .resolution_hz = TIMER_CLOCK,
        .intr_priority = 0,
    };
    gptimer_event_callbacks_t GPTimerCallback = {
        .on_alarm = BSP_Timer2AlarmCallback,
    };
    gptimer_alarm_config_t GPTimerAlarmConfig = {
        .reload_count = 0,
        .alarm_count = 1000,
        .flags.auto_reload_on_alarm = true,
    };

    if(BSP_Timer2Handle != NULL)
    {
        return;
    }

    ESP_ERROR_CHECK(gptimer_new_timer(&GPTimerConfig,&BSP_Timer2Handle));
    ESP_ERROR_CHECK(gptimer_register_event_callbacks(BSP_Timer2Handle,&GPTimerCallback,NULL));
    ESP_ERROR_CHECK(gptimer_set_alarm_action(BSP_Timer2Handle,&GPTimerAlarmConfig));
    ESP_ERROR_CHECK(gptimer_enable(BSP_Timer2Handle));
}

void Timer2_Enable(void)
{
    if(BSP_Timer2Handle == NULL)
    {
        return;
    }

    BSP_Timer2Stop();
    ESP_ERROR_CHECK(gptimer_set_raw_count(BSP_Timer2Handle,0));
    BSP_Timer2Start();
}

void Timer2_Disable(void)
{
    if(BSP_Timer2Handle == NULL)
    {
        return;
    }

    BSP_Timer2Stop();
    ESP_ERROR_CHECK(gptimer_set_raw_count(BSP_Timer2Handle,0));
}
