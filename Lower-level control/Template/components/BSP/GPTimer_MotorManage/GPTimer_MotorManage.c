#include "GPTimer_MotorManage.h"

#include "Configuration.h"

#include "driver/gptimer.h"
#include "esp_check.h"

static gptimer_handle_t BSP_BasicTimer7Handle = NULL;
static void (*BSP_BasicTimer7Callback)(void) = NULL;
static gptimer_alarm_config_t BSP_BasicTimer7AlarmConfig = {
    .reload_count = 0,
    .alarm_count = 2000,
    .flags.auto_reload_on_alarm = true,
};

static void BSP_BasicTimer7Start(void)
{
    esp_err_t Result = gptimer_start(BSP_BasicTimer7Handle);

    if((Result != ESP_OK) && (Result != ESP_ERR_INVALID_STATE))
    {
        ESP_ERROR_CHECK(Result);
    }
}

static void BSP_BasicTimer7Stop(void)
{
    esp_err_t Result = gptimer_stop(BSP_BasicTimer7Handle);

    if((Result != ESP_OK) && (Result != ESP_ERR_INVALID_STATE))
    {
        ESP_ERROR_CHECK(Result);
    }
}

static bool BSP_BasicTimer7AlarmCallback(gptimer_handle_t timer,const gptimer_alarm_event_data_t* edata,void* user_ctx)
{
    (void)timer;
    (void)edata;
    (void)user_ctx;

    if(BSP_BasicTimer7Callback != NULL)
    {
        BSP_BasicTimer7Callback();
    }
    return false;
}

void BasicTimer7_RegisterCallback(void (*Callback)(void))
{
    BSP_BasicTimer7Callback = Callback;
}

/**
  * @brief     电机管理定时器初始化
  * @param     无
  * @retval    无
  */
void BasicTimer7_Init(void)
{
    gptimer_config_t GPTimerConfig = {
        .clk_src = GPTIMER_CLK_SRC_DEFAULT,
        .direction = GPTIMER_COUNT_UP,
        .resolution_hz = TIMER_CLOCK,
        .intr_priority = 0,
    };
    gptimer_event_callbacks_t GPTimerCallback = {
        .on_alarm = BSP_BasicTimer7AlarmCallback,
    };

    if(BSP_BasicTimer7Handle != NULL)
    {
        return;
    }

    ESP_ERROR_CHECK(gptimer_new_timer(&GPTimerConfig,&BSP_BasicTimer7Handle));
    ESP_ERROR_CHECK(gptimer_register_event_callbacks(BSP_BasicTimer7Handle,&GPTimerCallback,NULL));
    ESP_ERROR_CHECK(gptimer_set_alarm_action(BSP_BasicTimer7Handle,&BSP_BasicTimer7AlarmConfig));
    ESP_ERROR_CHECK(gptimer_enable(BSP_BasicTimer7Handle));
}

void BasicTimer7_Enable(void)
{
    if(BSP_BasicTimer7Handle == NULL)
    {
        return;
    }

    BSP_BasicTimer7Stop();
    ESP_ERROR_CHECK(gptimer_set_raw_count(BSP_BasicTimer7Handle,0));
    BSP_BasicTimer7Start();
}

void BasicTimer7_Disable(void)
{
    if(BSP_BasicTimer7Handle == NULL)
    {
        return;
    }

    BSP_BasicTimer7Stop();
    ESP_ERROR_CHECK(gptimer_set_raw_count(BSP_BasicTimer7Handle,0));
}

void BasicTimer7_SetPeriodUS(uint32_t PeriodUS)
{
    if(BSP_BasicTimer7Handle == NULL)
    {
        return;
    }

    if(PeriodUS == 0)
    {
        PeriodUS = 1;
    }

    BSP_BasicTimer7AlarmConfig.alarm_count = PeriodUS;
    ESP_ERROR_CHECK(gptimer_set_alarm_action(BSP_BasicTimer7Handle,&BSP_BasicTimer7AlarmConfig));
}
