#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "musicos_core.h"
#include "musicos_ui.h"

void app_main(void)
{
    musicos_core_init();
    /* Hardware Beta: initialize display/touch with esp_lvgl_port here. */
    musicos_ui_init();

    while (1) {
        musicos_core_tick();
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
