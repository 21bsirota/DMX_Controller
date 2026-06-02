#ifndef LED_DRIVER_H
#define LED_DRIVER_H

#include "helpers.h"

#define LDO2_EN_PIN GPIO_NUM_21
#define APA102_DI   GPIO_NUM_40
#define APA102_CI   GPIO_NUM_45

void led_task(void *pvParameters);

#endif