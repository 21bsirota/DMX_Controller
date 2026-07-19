#include <Arduino.h>
#include "dmx.h"
#include "led_driver.h"

volatile uint8_t dmx_data[512] = {0};

enum SerialState {
    WAIT_HEADER_1,
    WAIT_HEADER_2,
    READ_DATA
};

SerialState state = WAIT_HEADER_1;
int data_index = 0;

void setup() {
    Serial.begin(115200); // USB CDC speed is ignored, runs at max USB speed
    setup_led();
}

void loop() {
    update_led();
    
    while (Serial.available()) {
        uint8_t b = Serial.read();
        
        switch(state) {
            case WAIT_HEADER_1:
                if (b == 0xAA) state = WAIT_HEADER_2;
                break;
            case WAIT_HEADER_2:
                if (b == 0x55) {
                    state = READ_DATA;
                    data_index = 0;
                } else if (b == 0xAA) {
                    state = WAIT_HEADER_2;
                } else {
                    state = WAIT_HEADER_1;
                }
                break;
            case READ_DATA:
                dmx_data[data_index++] = b;
                if (data_index >= 512) {
                    state = WAIT_HEADER_1;
                }
                break;
        }
    }
}

// Core 1 setup and loop
void setup1() {
    setup_dmx();
}

void loop1() {
    loop_dmx();
}
