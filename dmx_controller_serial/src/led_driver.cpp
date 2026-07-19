#include "led_driver.h"

// PIN_NEOPIXEL (GPIO 16) is defined by the board variant (pins_arduino.h)
Adafruit_NeoPixel pixels(1, PIN_NEOPIXEL, NEO_GRB + NEO_KHZ800);

void setup_led() {
    pixels.begin();
    pixels.setPixelColor(0, pixels.Color(0, 0, 0));
    pixels.show();
}

void update_led() {
    // Display DMX channels 1-3 as RGB on the onboard NeoPixel
    pixels.setPixelColor(0, pixels.Color(dmx_data[0], dmx_data[1], dmx_data[2]));
    pixels.show();
}

