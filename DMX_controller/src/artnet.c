#include "artnet.h"

extern uint8_t dmx_data[512];
extern SemaphoreHandle_t dmx_mutex;

void artnet_parse(uint8_t *data, int len, int sock, struct sockaddr_in *source_addr) {
    if (len < 12) return; 

    if (memcmp(data, "Art-Net\0", 8) != 0) return;

    uint16_t opcode = data[8] | (data[9] << 8);

    if (opcode == OPCODE_ARTDMX) { 
        // Only respond to ARTNET_UNIVERSE universe commands
        // if (data[14] != 0 || data[15] != 0) return;
        if ((data[14] | (data[15] << 8)) != ARTNET_UNIVERSE) return;

        ESP_LOGI("ARTNET", "Received ArtDmx Packet. CH1: %d, CH2: %d, CH3: %d", data[18], data[19], data[20]);
        
        if (len >= 18) {
            uint16_t dmx_length = (data[16] << 8) | data[17];
            
            if (dmx_length > 512) dmx_length = 512;

            if (len >= 18 + dmx_length) {
                if (xSemaphoreTake(dmx_mutex, pdMS_TO_TICKS(10)) == pdTRUE) {
                    memcpy(dmx_data, &data[18], dmx_length);
                    xSemaphoreGive(dmx_mutex);
                }
            }
        }
    } else if (opcode == OPCODE_ARTPOLL) { 
        ESP_LOGI("ARTNET", "Received ArtPoll Packet");
        
        // An ArtPollReply must be 239 bytes
        uint8_t reply[239] = {0};
        
        // Signature
        memcpy(reply, "Art-Net\0", 8);
        
        // OpCode: ArtPollReply (0x2100) -> 0x00, 0x21 (Little Endian)
        reply[8] = 0x00;
        reply[9] = 0x21;

        // IP Address (ESP32 Static IP)
        reply[10] = 192;
        reply[11] = 168;
        reply[12] = 7;
        reply[13] = 1;

        // Port: 6454 -> 0x1936 (Little Endian)
        reply[14] = 0x36;
        reply[15] = 0x19;

        // Version Info
        reply[16] = 0x00;
        reply[17] = 0x01;

        // OEM Code (0xFFFF means unknown/development)
        reply[21] = 0xFF;
        reply[22] = 0xFF;

        // Short Name (Max 18 bytes, null terminated)
        strncpy((char *)&reply[26], "UM Feather S2", 17);

        // Long Name (Max 64 bytes, null terminated)
        strncpy((char *)&reply[44], "Feather S2 USB Art-Net Node", 63);

        // Node Report (Max 64 bytes, null terminated)
        strncpy((char *)&reply[108], "#0001 [0000] Node Up.", 63);

        // Number of Ports (1 port)
        reply[172] = 0;
        reply[173] = 1;

        // Port 1 Type (Bit 7 = Output DMX)
        reply[174] = 0x80;

        // Port 1 Status (Bit 7 = Data Transmitting)
        reply[182] = 0x80;

        // MAC Address
        reply[201] = 0x02;
        reply[202] = 0x02;
        reply[203] = 0x84;
        reply[204] = 0x6A;
        reply[205] = 0x96;
        reply[206] = 0x00;

        // Bind IP
        reply[207] = 192;
        reply[208] = 168;
        reply[209] = 7;
        reply[210] = 1;

        // Send the reply back to the host computer
        sendto(sock, reply, sizeof(reply), 0, (struct sockaddr *)source_addr, sizeof(*source_addr));
    } else {
        ESP_LOGI("ARTNET", "Received ArtNet Packet With Unknown Opcode: %x", opcode);
    }
}