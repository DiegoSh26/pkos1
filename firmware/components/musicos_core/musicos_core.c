#include "musicos_core.h"
#include "esp_log.h"

static const char *TAG = "MusicOS";

void musicos_core_init(void)
{
    ESP_LOGI(TAG, "MusicOS Beta 1.0.0 boot");
}

void musicos_core_tick(void)
{
    /* Future: power, storage and event processing. */
}
