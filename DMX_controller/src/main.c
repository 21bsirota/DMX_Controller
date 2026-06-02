#include "main.h"

uint8_t dmx_data[512] = {0};
SemaphoreHandle_t dmx_mutex = NULL;

void app_main() {
    dmx_mutex = xSemaphoreCreateMutex();

    if (dmx_mutex != NULL) {
        xSemaphoreGive(dmx_mutex);
        ESP_LOGI("MAIN", "Mutex Successfully Created");
    }

    xTaskCreate(led_task, "LED_TASK", 2048, NULL, 1, NULL);
    ESP_LOGI("MAIN", "LED task started");

    xTaskCreate(dmx_task, "DMX_TASK", 4096, NULL, 15, NULL);
    ESP_LOGI("MAIN", "DMX task started");

    ncm_init();

    vTaskDelete(NULL);
}