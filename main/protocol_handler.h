#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef bool (*protocol_send_fn)(const char* json, size_t len);

typedef enum {
    SRC_UNKNOWN = 0,
    SRC_BLE     = 1,
    SRC_MQTT    = 2,
} protocol_src_t;

typedef enum {
    MSG_UNDEFINED   = 0,
    MSG_SET_COMMAND = 1,
    MSG_REQUEST     = 2,
    MSG_INFO        = 3,
    MSG_ACK         = 4,
    MSG_OTA         = 5,
} msg_type_t; // :contentReference[oaicite:3]{index=3}

typedef enum {
    CMD_UNDEFINED        = 0,
    CMD_FAN_STATE        = 1,
    CMD_FAN_SPEED        = 2,
    CMD_LIGHT_STATE      = 3,
    CMD_LIGHT_COLOR      = 4,
    CMD_LIGHT_BRIGHTNESS = 5,
    CMD_BATTERY_STATUS   = 6,
    CMD_WIFI_INFO        = 7,
    CMD_WIFI_LIST        = 8,
} cmd_code_t; // :contentReference[oaicite:4]{index=4}

typedef struct {
    msg_type_t msg_type;
    uint32_t   msg_id;
    cmd_code_t cmd_code;
    int        result_present;
    int        result; // 0/1
} protocol_msg_meta_t;

typedef struct {
    // SET_COMMAND: app/web/mobile -> device
    // INFO: device -> app/web/mobile
    // REQUEST: app/web/mobile -> device
    // ACK: device -> app/web/mobile/web
    void (*on_fan_speed)(protocol_src_t src, const protocol_msg_meta_t* meta, int fan_speed /*1..10*/);
    void (*on_light_color)(protocol_src_t src, const protocol_msg_meta_t* meta, uint32_t rgb24 /*0xRRGGBB*/);
    void (*on_light_brightness)(protocol_src_t src, const protocol_msg_meta_t* meta, int brightness /*20..100*/);
    void (*on_wifi_info)(protocol_src_t src, const protocol_msg_meta_t* meta, const char* wifi_ssid, const char* password);

    // Called on any parse/validation error (optional but useful)
    void (*on_error)(protocol_src_t src, const char* reason);
} protocol_callbacks_t;

typedef struct {
    // Optional: keep last seen msg_id if you want to track monotonic behavior.
    // Protocol note: msg_id increases except replies reuse request id. :contentReference[oaicite:7]{index=7}
    uint32_t last_non_reply_msg_id;

    protocol_callbacks_t cb;
            // NEW: wire these to your BLE/MQTT publish functions (you said you already have them)
    protocol_send_fn send_ble;   // publish/notify to BLE
    protocol_send_fn send_mqtt;  // publish to MQTT topic
} protocol_ctx_t;

// Main entry: call this with the raw JSON payload you received.
uint8_t protocol_handle_json(protocol_ctx_t* ctx, protocol_src_t src, const char* json, size_t json_len);
char* build_request_response_json(uint32_t msg_id, int cmd_code);

#ifdef __cplusplus
}
#endif
