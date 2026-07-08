#include "GPTimer_MotorPulse.h"

#include "Configuration.h"

#include "driver/gptimer.h"
#include "esp_check.h"

#define MOTOR_PULSE_WIDTH_US (10)

static gptimer_handle_t BSP_Timer1Handle = NULL;
static void (*BSP_Timer1Callback)(void) = NULL;

static void BSP_Timer1Start(void)
{
    esp_err_t Result = gptimer_start(BSP_Timer1Handle);

    if((Result != ESP_OK) && (Result != ESP_ERR_INVALID_STATE))
    {
        ESP_ERROR_CHECK(Result);
    }
}

static void BSP_Timer1Stop(void)
{
    esp_err_t Result = gptimer_stop(BSP_Timer1Handle);

    if((Result != ESP_OK) && (Result != ESP_ERR_INVALID_STATE))
    {
        ESP_ERROR_CHECK(Result);
    }
}

static bool BSP_Timer1AlarmCallback(gptimer_handle_t timer,const gptimer_alarm_event_data_t* edata,void* user_ctx)
{
    (void)timer;
    (void)edata;
    (void)user_ctx;

    if(BSP_Timer1Callback != NULL)
    {
        BSP_Timer1Callback();
    }
    return false;
}

void Timer1_RegisterCallback(void (*Callback)(void))
{
    BSP_Timer1Callback = Callback;
}

/**
  * @brief     电机脉冲定时器初始化
  * @param     无
  * @retval    无
  */
void Timer1_Init(void)
{
    gptimer_config_t GPTimerConfig = {
        .clk_src = GPTIMER_CLK_SRC_DEFAULT,
        .direction = GPTIMER_COUNT_UP,
        .resolution_hz = TIMER_CLOCK,
        .intr_priority = 0,
    };
    gptimer_event_callbacks_t GPTimerCallback = {
        .on_alarm = BSP_Timer1AlarmCallback,
    };
    gptimer_alarm_config_t GPTimerAlarmConfig = {
        .reload_count = 0,
        .alarm_count = MOTOR_PULSE_WIDTH_US,
        .flags.auto_reload_on_alarm = false,
    };

    if(BSP_Timer1Handle != NULL)
    {
        return;
    }

    ESP_ERROR_CHECK(gptimer_new_timer(&GPTimerConfig,&BSP_Timer1Handle));
    ESP_ERROR_CHECK(gptimer_register_event_callbacks(BSP_Timer1Handle,&GPTimerCallback,NULL));
    ESP_ERROR_CHECK(gptimer_set_alarm_action(BSP_Timer1Handle,&GPTimerAlarmConfig));
    ESP_ERROR_CHECK(gptimer_enable(BSP_Timer1Handle));
}

void Timer1_Enable(void)
{
    if(BSP_Timer1Handle == NULL)
    {
        return;
    }

    BSP_Timer1Stop();
    ESP_ERROR_CHECK(gptimer_set_raw_count(BSP_Timer1Handle,0));
    BSP_Timer1Start();
}

void Timer1_Disable(void)
{
    if(BSP_Timer1Handle == NULL)
    {
        return;
    }

    BSP_Timer1Stop();
    ESP_ERROR_CHECK(gptimer_set_raw_count(BSP_Timer1Handle,0));
}
