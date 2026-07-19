#include "dmx.h"

// We use Serial1 for DMX output.
// On Feather RP2040, Serial1 is physically the TX pin (GPIO 0).
void setup_dmx() {
    // 250000 baud, 8 data bits, no parity, 2 stop bits
    Serial1.setInvertTX(true); // Invert TX for the 6N137 optoisolator
    Serial1.begin(250000, SERIAL_8N2);
}

void loop_dmx() {
    // Send Break
    // Temporarily switch baud rate to 90k to send a 100us low (Break) + 22us high (MAB)
    Serial1.flush(); // wait for previous TX to complete
    Serial1.setInvertTX(true); 
    Serial1.begin(90000, SERIAL_8N1);
    Serial1.write((uint8_t)0x00);
    Serial1.flush(); // Wait for break to finish sending

    // Send MAB + Data
    Serial1.setInvertTX(true);
    Serial1.begin(250000, SERIAL_8N2);
    Serial1.write((uint8_t)0x00); // Null start code
    // Cast volatile uint8_t* to const uint8_t* for writing
    Serial1.write((const uint8_t*)dmx_data, 512);
    
    // Slight delay to control refresh rate and prevent task starvation
    delay(5);
}
