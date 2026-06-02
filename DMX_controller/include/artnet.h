#ifndef ARTNET_H
#define ARTNET_H

#include "helpers.h"

#define ARTNET_UNIVERSE 0

#define OPCODE_ARTDMX  0x5000
#define OPCODE_ARTPOLL 0x2000

void artnet_parse(uint8_t *data, int len, int sock, struct sockaddr_in *source_addr);

#endif