#include "protocol_handler.h"

#include <string.h>
#include <stdlib.h>
#include "cJSON.h"
#include "esp_log.h"
#include "fan_control.h"
#include "rgb_led.h"
#include "ota.h"
#include "mqtt.h"

static const char* TAG = "PROTO";

static void report_err(protocol_ctx_t* ctx, protocol_src_t src, const char* reason) {
    ESP_LOGW(TAG, "Protocol error: %s", reason);
    if (ctx && ctx->cb.on_error) ctx->cb.on_error(src, reason);
}

static bool json_get_int(const cJSON* obj, const char* key, int* out) {
    const cJSON* it = cJSON_GetObjectItemCaseSensitive(obj, key);
    if (!cJSON_IsNumber(it)) return false;
    *out = it->valueint;
    return true;
}

static bool json_get_u32(const cJSON* obj, const char* key, uint32_t* out) {
    const cJSON* it = cJSON_GetObjectItemCaseSensitive(obj, key);
    if (!cJSON_IsNumber(it)) return false;
    double v = it->valuedouble;
    if (v < 0 || v > 4294967295.0) return false;
    *out = (uint32_t)it->valuedouble;
    return true;
}

static const char* json_get_str(const cJSON* obj, const char* key) {
    const cJSON* it = cJSON_GetObjectItemCaseSensitive(obj, key);
    if (!cJSON_IsString(it) || it->valuestring == NULL) return NULL;
    return it->valuestring;
}

static bool in_range(int v, int lo, int hi) {
    return (v >= lo && v <= hi);
}

static bool handle_params(protocol_ctx_t* ctx, protocol_src_t src,
                          const protocol_msg_meta_t* meta, const cJSON* params) {
    ESP_LOGI("handle_params", "handle_params: cmd_code=%d", meta->cmd_code);
    if (!params || !cJSON_IsObject(params)) {
        // Some frames (REQUEST with cmd_code only) may not include parameters.
        ESP_LOGI("handle_params", "No parameters provided");
        return true;
    }

    switch (meta->cmd_code) {

        case CMD_FAN_SPEED: {
            int speed;
            if (!json_get_int(params, "fan_speed", &speed)) {
                report_err(ctx, src, "Missing/invalid parameters.fan_speed");
                return false;
            }

            if (!in_range(speed, 0, 10)) {
                report_err(ctx, src, "fan_speed out of range (0..10)");
                return false;
            }
            if (ctx->cb.on_fan_speed) ctx->cb.on_fan_speed(src, meta, speed);
            return true;
        }

        case CMD_LIGHT_COLOR: {
            uint32_t color;
            if (!json_get_u32(params, "light_color", &color)) {
                report_err(ctx, src, "Missing/invalid parameters.light_color");
                return false;
            }
            // light_color -> 24 bit rgb :contentReference[oaicite:9]{index=9}
            if (color > 0xFFFFFFu) {
                report_err(ctx, src, "light_color out of range (0..0xFFFFFF)");
                return false;
            }
            if (ctx->cb.on_light_color) ctx->cb.on_light_color(src, meta, color);
            return true;
        }

        case CMD_LIGHT_BRIGHTNESS: {
            int b;
            if (!json_get_int(params, "light_brightness", &b)) {
                report_err(ctx, src, "Missing/invalid parameters.light_brightness");
                return false;
            }
            // brightness -> 0-5 :contentReference[oaicite:10]{index=10}
            if (!in_range(b, 0, 5)) {
                report_err(ctx, src, "light_brightness out of range (0..5)");
                return false;
            }
            if (ctx->cb.on_light_brightness) ctx->cb.on_light_brightness(src, meta, b);
            return true;
        }

        case CMD_WIFI_INFO: {
            const char* ssid = json_get_str(params, "wifi_ssid");
            const char* pass = json_get_str(params, "wifi_passwd");
            if (ctx->cb.on_wifi_info) ctx->cb.on_wifi_info(src, meta, ssid, pass);
            return true;
        }

        case CMD_UNDEFINED:
        default:
            // cmd_code=0 is used for "REQUEST all info" and "INFO all info response" :contentReference[oaicite:12]{index=12}
            // If parameters exist, you can treat it as a multi-field update:
            // fan_state, fan_speed, light_state, light_color, light_brightness, battery_status ...
            {
                // best-effort parse of known keys when cmd_code==0
                int v;
                uint32_t u;

                // if (json_get_int(params, "fan_state", &v) && ctx->cb.on_fan_state) ctx->cb.on_fan_state(src, meta, v);
                if (json_get_int(params, "fan_speed", &v) && ctx->cb.on_fan_speed) ctx->cb.on_fan_speed(src, meta, v);
                // if (json_get_int(params, "light_state", &v) && ctx->cb.on_light_state) ctx->cb.on_light_state(src, meta, v);
                if (json_get_u32(params, "light_color", &u) && ctx->cb.on_light_color) ctx->cb.on_light_color(src, meta, u);
                if (json_get_int(params, "light_brightness", &v) && ctx->cb.on_light_brightness) ctx->cb.on_light_brightness(src, meta, v);
                // if (json_get_int(params, "battery_status", &v) && ctx->cb.on_battery_status) ctx->cb.on_battery_status(src, meta, v);
                return true;
            }
    }
}

uint8_t protocol_handle_json(protocol_ctx_t* ctx, protocol_src_t src, const char* json, size_t json_len) {

    ESP_LOGI("protocol_handle_json", "protocol_handle_json: src=%d, json_len=%zu", src, json_len);
    ESP_LOGI("protocol_handle_json", "JSON: %.*s", (int)json_len, json);

    if (!ctx || !json || json_len == 0) {
        report_err(ctx, src, "Null/empty input");
        return 0;
    }

    // Ensure null-terminated string for cJSON (incoming may not be).
    char* buf = (char*)malloc(json_len + 1);
    if (!buf) {
        report_err(ctx, src, "malloc failed");
        return 0;
    }
    memcpy(buf, json, json_len);
    buf[json_len] = '\0';

    cJSON* root = cJSON_Parse(buf);
    free(buf);

    char* json_test = cJSON_Print(root);
    ESP_LOGI("protocol_handle_json", "Parsed JSON: %s", json_test);
    free(json_test);

    if (!root) {
        report_err(ctx, src, "Invalid JSON");
        return 0;
    }

    protocol_msg_meta_t meta = {0};

    int msg_type_i = 0;
    int cmd_code_i = 0;

    if (!json_get_int(root, "msg_type", &msg_type_i)) {
        cJSON_Delete(root);
        report_err(ctx, src, "Missing/invalid msg_type");
        return 0;
    }
    if (!json_get_u32(root, "msg_id", &meta.msg_id)) {
        cJSON_Delete(root);
        report_err(ctx, src, "Missing/invalid msg_id");
        return 0;
    }
    if (!json_get_int(root, "cmd_code", &cmd_code_i)) {
        cJSON_Delete(root);
        report_err(ctx, src, "Missing/invalid cmd_code");
        return 0;
    }

    meta.msg_type = (msg_type_t)msg_type_i;
    meta.cmd_code = (cmd_code_t)cmd_code_i;

    // Optional result
    meta.result_present = 0;
    meta.result = 0;
    {
        int r = 0;
        if (json_get_int(root, "result", &r)) {
            meta.result_present = 1;
            meta.result = r;
        }
    }

    // Track msg_id monotonicity only for non-replies (optional)
    // Protocol note: "msg_id ... replies reuse incoming id" :contentReference[oaicite:13]{index=13}
    if (meta.msg_type != MSG_ACK) {
        if (meta.msg_id > ctx->last_non_reply_msg_id) {
            ctx->last_non_reply_msg_id = meta.msg_id;
        }
    }

    const cJSON* params = cJSON_GetObjectItemCaseSensitive(root, "parameters");

    uint8_t ret = 1;

    ESP_LOGI("protocol_handle_json", "Handling msg_type=%d, cmd_code=%d", meta.msg_type, meta.cmd_code);
    // char* debug_params = cJSON_Print(params);
    // ESP_LOGI("protocol_handle_json", "Parameters: %s", debug_params);
    // free(debug_params);

    switch (meta.msg_type) {
        case MSG_SET_COMMAND:
            ret = handle_params(ctx, src, &meta, params);
            break;
        case MSG_INFO:
        case MSG_ACK:
            // For these, cmd_code selects which parameter(s) to parse (or cmd_code=0 "all info").
            
            break;

        case MSG_REQUEST:
        {
            // REQUEST may come with cmd_code only; cmd_code=0 means request all (except wifi_info per spec). :contentReference[oaicite:14]{index=14}
            // Still parse parameters if any (rare).
            // ok = handle_params(ctx, src, &meta, params);
            char* response = build_request_response_json(meta.msg_id, meta.cmd_code);
            if (response) {
                if (src == SRC_BLE && ctx->send_ble) {
                    ctx->send_ble(response, strlen(response));
                }
                else if (src == SRC_MQTT && ctx->send_mqtt) {
                    ctx->send_mqtt(response, strlen(response));
                }
                free(response);
            }
            ret = 2;
        }
            break;

        case MSG_OTA:
            // Handle OTA messages if needed
            {
                const char* firmware_url = json_get_str(params, "firmware_url");
                if (firmware_url) {
                    mqtt_stop(); // Stop MQTT before OTA
                    esp_err_t ota_ret = ota_start(firmware_url);
                    if (ota_ret != ESP_OK) {
                        report_err(ctx, src, "Failed to start OTA");
                        ret = 0;
                        mqtt_start(); // Restart MQTT on failure
                    } else {
                        ESP_LOGI(TAG, "OTA started successfully");
                        ret = 2; // Indicate handled
                    }
                } else {
                    report_err(ctx, src, "Missing/invalid parameters.firmware_url");
                    ret = 0;
                }
            }
            break;

        default:
            report_err(ctx, src, "Unknown msg_type");
            ret = 0;
            break;
    }

    cJSON_Delete(root);
    return ret;
}

char* build_request_response_json(uint32_t msg_id, int cmd_code)
{
    ESP_LOGI("build_request_response_json", "msg_id=%lu, cmd_code=%d", msg_id, cmd_code);

    cJSON* root = cJSON_CreateObject();
    cJSON_AddNumberToObject(root, "msg_type", 3);   // INFO
    cJSON_AddNumberToObject(root, "msg_id", msg_id);
    cJSON_AddNumberToObject(root, "cmd_code", cmd_code);

    cJSON* params = cJSON_CreateObject();
    cJSON_AddItemToObject(root, "parameters", params);

    if (cmd_code == 0) {
        // ALL INFO
        cJSON_AddNumberToObject(params, "fan_state", get_fan_state());
        cJSON_AddNumberToObject(params, "fan_speed", get_fan_speed());
        cJSON_AddNumberToObject(params, "light_state", get_light_state());
        cJSON_AddNumberToObject(params, "light_color", get_light_color());
        cJSON_AddNumberToObject(params, "light_brightness", get_light_brightness());
    } else {
        // SINGLE VALUE
        switch (cmd_code) {
            case 1: cJSON_AddNumberToObject(params, "fan_state", get_fan_state()); break;
            case 2: cJSON_AddNumberToObject(params, "fan_speed", get_fan_speed()); break;
            case 3: cJSON_AddNumberToObject(params, "light_state", get_light_state()); break;
            case 4: cJSON_AddNumberToObject(params, "light_color", get_light_color()); break;
            case 5: cJSON_AddNumberToObject(params, "light_brightness", get_light_brightness()); break;
            default:
                cJSON_Delete(root);
                return NULL;
        }
    }

    char* out = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    return out;   // caller frees()
}

