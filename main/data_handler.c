#include "data_handler.h"
#include "cJSON.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "esp_log.h"
#include "fan_control.h"
#include "protocol_handler.h"
#include "callbacks.h"
#include "protocol_router.h"
#include "ble.h"
#include "mqtt.h"

static protocol_ctx_t g_proto = {
    .last_non_reply_msg_id = 0,
    .cb = {
        .on_fan_speed = on_fan_speed,
        // .on_fan_state = on_fan_state,
        // .on_light_state = on_light_state,
        .on_light_color = on_light_color,
        .on_light_brightness = on_light_brightness,
        .on_wifi_info = on_wifi_info
    },

	.send_ble = ble_send_data,
	.send_mqtt = mqtt_publish,
};

uint8_t incoming_data_handler(protocol_src_t src, const char* payload, size_t len) {
	ESP_LOGI("incoming_data_handler", "Received data from source %d: %.*s", src, (int)len, payload);
	uint8_t applied = protocol_handle_json(&g_proto, src, payload, len);

	if(applied != 2) 
        (void)protocol_route_and_reply(&g_proto, src, payload, len, applied);

    return applied;
}

void send_config_info(protocol_src_t target)
{
    char* response = build_request_response_json(0, 0); // msg_id=0 for unsolicited INFO
    if (response) {
        if (target == SRC_BLE && g_proto.send_ble) {
            g_proto.send_ble(response, strlen(response));
        }
        else if (target == SRC_MQTT && g_proto.send_mqtt) {
            g_proto.send_mqtt(response, strlen(response));
        }
        free(response);
    }
}