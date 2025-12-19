#ifndef CALLBACKS_H
#define CALLBACKS_H

#include "protocol_handler.h"

// void on_fan_state(protocol_src_t src, const protocol_msg_meta_t* meta, int fan_state);
void on_fan_speed(protocol_src_t src, const protocol_msg_meta_t* meta, int fan_speed);
// void on_light_state(protocol_src_t src, const protocol_msg_meta_t* meta, int light_state);
void on_light_color(protocol_src_t src, const protocol_msg_meta_t* meta, uint32_t rgb24);
void on_light_brightness(protocol_src_t src, const protocol_msg_meta_t* meta, int brightness);
void on_wifi_info(protocol_src_t src, const protocol_msg_meta_t* meta,const char* wifi_ssid, const char* password);


#endif /* CALLBACKS_H */