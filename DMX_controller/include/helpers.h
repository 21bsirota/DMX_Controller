#ifndef HELPERS_H
#define HELPERS_H

#include "esp_log.h"
#include "esp_event.h"
#include "esp_check.h"
#include "nvs_flash.h"
#include "esp_mac.h"
#include "esp_netif.h"
#include "esp_rom_sys.h"

#include "tusb.h"
#include "tinyusb.h"
#include "tinyusb_default_config.h"
#include "tinyusb_net.h"

#include "lwip/sockets.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "driver/uart.h"
#include "driver/gpio.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

extern uint8_t dmx_data[512];
extern SemaphoreHandle_t dmx_mutex;

#endif