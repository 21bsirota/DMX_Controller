#ifndef LED_DRIVER_H
#define LED_DRIVER_H

#include <Arduino.h>
#include <Adafruit_NeoPixel.h>

extern volatile uint8_t dmx_data[512];

void setup_led();
void update_led();

#endif
