#ifndef DATA_HANDLER_H
#define DATA_HANDLER_H

#include <stdint.h>
#include <stddef.h>
#include "protocol_handler.h"

void dataHandler(char* data, uint32_t data_length);
uint8_t incoming_data_handler(protocol_src_t src, const char* payload, size_t len);
void send_config_info(protocol_src_t target);

#endif /* DATA_HANDLER_H */