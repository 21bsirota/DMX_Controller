#ifndef DMX_H
#define DMX_H

#include "helpers.h"

// DMX Parameters
#define DMX_UART_NUM UART_NUM_1
#define DMX_TX_PIN 43
#define DMX_PACKET_SIZE 513 // 1 Null Start Code + 512 Data Channels

void dmx_task(void *pvParameters);

#endif