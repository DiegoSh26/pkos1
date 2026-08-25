#include "musicos_ui.h"
#include "esp_log.h"

static const char *TAG = "MusicOS.UI";

void musicos_ui_init(void)
{
    /*
      Beta hardware placeholder.
      Next step after board arrival:
      - initialize esp_lvgl_port
      - create 240x320 display
      - port Home / Music / Notes / Studio screens from simulator
    */
    ESP_LOGI(TAG, "UI layer ready for LVGL port");
}
