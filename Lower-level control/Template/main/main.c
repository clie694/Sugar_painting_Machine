#include "Init.h"
#include "Appalication.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

void app_main(void)
{
    Init();

    while(1)
    {
        Appalication();
        vTaskDelay(pdMS_TO_TICKS(1));
    }
}
