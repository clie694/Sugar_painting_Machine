#include "GPTimer_SystemTick.h"

#include "Configuration.h"

#include "driver/gptimer.h"
#include "esp_check.h"

static gptimer_handle_t BSP_BasicTimer6Handle = NULL;
static void (*BSP_BasicTimer6Callback)(void) = NULL;

static bool BSP_BasicTimer6AlarmCallback(gptimer_handle_t timer,const gptimer_alarm_event_data_t* edata,void* user_ctx)
{
    (void)timer;
    (void)edata;
    (void)user_ctx;

    if(BSP_BasicTimer6Callback != NULL)
    {
        BSP_BasicTimer6Callback();
    }
    return false;
}

void BasicTimer6_RegisterCallback(void (*Callback)(void))
{
    BSP_BasicTimer6Callback = Callback;
}

/**
  * @brief     系统时基初始化
  * @param     无
  * @retval    无
  */
void BasicTimer6_Init(void)
{
    gptimer_config_t GPTimerConfig = {
        .clk_src = GPTIMER_CLK_SRC_DEFAULT,
        .direction = GPTIMER_COUNT_UP,
        .resolution_hz = TIMER_CLOCK,
        .intr_priority = 0,
    };
    gptimer_event_callbacks_t GPTimerCallback = {
        .on_alarm = BSP_BasicTimer6AlarmCallback,
    };
    gptimer_alarm_config_t GPTimerAlarmConfig = {
        .reload_count = 0,
        .alarm_count = 1000,
        .flags.auto_reload_on_alarm = true,
    };

    if(BSP_BasicTimer6Handle != NULL)
    {
        return;
    }

    ESP_ERROR_CHECK(gptimer_new_timer(&GPTimerConfig,&BSP_BasicTimer6Handle));
    ESP_ERROR_CHECK(gptimer_register_event_callbacks(BSP_BasicTimer6Handle,&GPTimerCallback,NULL));
    ESP_ERROR_CHECK(gptimer_set_alarm_action(BSP_BasicTimer6Handle,&GPTimerAlarmConfig));
    ESP_ERROR_CHECK(gptimer_enable(BSP_BasicTimer6Handle));
    ESP_ERROR_CHECK(gptimer_start(BSP_BasicTimer6Handle));
}
