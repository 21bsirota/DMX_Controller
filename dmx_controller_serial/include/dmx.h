#ifndef DMX_H
#define DMX_H

#include <Arduino.h>

extern volatile uint8_t dmx_data[512];

void setup_dmx();
void loop_dmx();

#endif
