#include "dmx.h"

extern uint8_t dmx_data[512];
extern SemaphoreHandle_t dmx_mutex;

void dmx_task(void *pvParameters) {
    // UART configuration for DMX (8N2 at 250,000 baud)
    uart_config_t uart_config = {
        .baud_rate = 250000,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_2,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    // Initialize UART1
    uart_driver_install(DMX_UART_NUM, DMX_PACKET_SIZE * 2, 0, 0, NULL, 0);
    uart_param_config(DMX_UART_NUM, &uart_config);
    uart_set_pin(DMX_UART_NUM, DMX_TX_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);

    // Inverse UART1 line for optoisolator inversion
    uart_set_line_inverse(DMX_UART_NUM, UART_SIGNAL_TXD_INV);

    uint8_t data[DMX_PACKET_SIZE] = {0};

    while(1) {
        // Lock and copy the latest DMX channels coming from Art-Net
        if (xSemaphoreTake(dmx_mutex, pdMS_TO_TICKS(10)) == pdTRUE) {
            data[0] = 0x00; // Mandatory DMX Null Start Code
            memcpy(&data[1], dmx_data, 512);
            xSemaphoreGive(dmx_mutex);
        }

        // Wait to ensure the previous transmission has fully cleared the wire
        uart_wait_tx_done(DMX_UART_NUM, portMAX_DELAY);

        // Send Break and Mark After Break
        // Drop baud rate to 90k to stretch a single 0x00 byte into a perfect 100us Break + 22us MAB
        uart_set_baudrate(DMX_UART_NUM, 90000);
        uint8_t break_byte = 0x00;
        uart_write_bytes(DMX_UART_NUM, &break_byte, 1);
        
        // Wait for the break byte to finish physically sending
        uart_wait_tx_done(DMX_UART_NUM, portMAX_DELAY); 

        // Transmit the DMX Frame
        // Restore standard DMX baud rate (250k) and push the 513-byte frame
        uart_set_baudrate(DMX_UART_NUM, 250000);
        uart_write_bytes(DMX_UART_NUM, data, DMX_PACKET_SIZE);

        // A brief yield to prevent task starvation. This paces the DMX refresh rate.
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}