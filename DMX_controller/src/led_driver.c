#include "led_driver.h"

static void apa102_send_byte(uint8_t b) {
    for (int i = 7; i >= 0; i--) {
        gpio_set_level(APA102_DI, (b >> i) & 1);
        gpio_set_level(APA102_CI, 1);
        gpio_set_level(APA102_CI, 0);
    }
}

static void drive_led(uint8_t red, uint8_t green, uint8_t blue) {
    for (int i = 0; i < 4; i++) apa102_send_byte(0x00);
    apa102_send_byte(0xFF);
    apa102_send_byte(blue);
    apa102_send_byte(green);
    apa102_send_byte(red);
    for (int i = 0; i < 4; i++) apa102_send_byte(0xFF);
}

static void init_led() {
    gpio_reset_pin(LDO2_EN_PIN);
    gpio_set_direction(LDO2_EN_PIN, GPIO_MODE_OUTPUT);
    gpio_set_level(LDO2_EN_PIN, 1);

    gpio_reset_pin(APA102_DI);
    gpio_set_direction(APA102_DI, GPIO_MODE_OUTPUT);
    gpio_reset_pin(APA102_CI);
    gpio_set_direction(APA102_CI, GPIO_MODE_OUTPUT);

    gpio_reset_pin(GPIO_NUM_13);
    gpio_set_direction(GPIO_NUM_13, GPIO_MODE_OUTPUT);
    gpio_set_level(GPIO_NUM_13, 0);

    drive_led(0, 0, 0);
}

void led_task(void *pvParameters) {
    init_led();
    ESP_LOGI("LED", "LED Initialized");

    while (1) {
        if (xSemaphoreTake(dmx_mutex, portMAX_DELAY) == pdTRUE) {
            drive_led(dmx_data[0], dmx_data[1], dmx_data[2]);

            xSemaphoreGive(dmx_mutex);
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}