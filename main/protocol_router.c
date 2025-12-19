#include "protocol_handler.h"
#include "cJSON.h"
#include "esp_log.h"
#include <string.h>
#include <stdlib.h>

static const char* TAG = "PROTO_ROUTE";

static char* build_reply_json(const char* incoming_json, size_t incoming_len, int new_msg_type, size_t* out_len, bool applied) {
    *out_len = 0;

    // cJSON needs null-terminated string
    char* buf = (char*)malloc(incoming_len + 1);
    if (!buf) return NULL;
    memcpy(buf, incoming_json, incoming_len);
    buf[incoming_len] = '\0';

    cJSON* root = cJSON_Parse(buf);
    free(buf);
    if (!root) return NULL;

    // overwrite msg_type
    cJSON* msg_type = cJSON_GetObjectItemCaseSensitive(root, "msg_type");
    if (!msg_type || !cJSON_IsNumber(msg_type)) {
        cJSON_Delete(root);
        return NULL;
    }
    msg_type->valueint = new_msg_type;
    msg_type->valuedouble = (double)new_msg_type;

    // (optional) if you want ACK to always include "result":1 when missing
    if (new_msg_type == MSG_ACK) {
        cJSON* res = cJSON_GetObjectItemCaseSensitive(root, "result");
        if (!res) {
            cJSON_AddNumberToObject(root, "result", applied ? 1 : 0);
        }
    }

    char* out = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);

    if (!out) return NULL;
    *out_len = strlen(out);
    return out; // caller frees()
}

static bool send_with(protocol_send_fn fn, const char* json, size_t len) {
    if (!fn) return false;
    return fn(json, len);
}

/**
 * Routing rule you asked:
 *  - incoming MQTT  -> ACK on MQTT, INFO on BLE
 *  - incoming BLE   -> ACK on BLE,  INFO on MQTT
 */
bool protocol_route_and_reply(protocol_ctx_t* ctx,
                              protocol_src_t src,
                              const char* incoming_json,
                              size_t incoming_len, bool applied) {
    if (!ctx || !incoming_json || incoming_len == 0) return false;

    bool ok = true;

    // Build ACK
    size_t ack_len = 0;
    char* ack_json = build_reply_json(incoming_json, incoming_len, MSG_ACK, &ack_len, applied);
    if (!ack_json) {
        ESP_LOGW(TAG, "Failed to build ACK");
        return false;
    }

    // Build INFO
    size_t info_len = 0;
    char* info_json = build_reply_json(incoming_json, incoming_len, MSG_INFO, &info_len, applied);
    if (!info_json) {
        free(ack_json);
        ESP_LOGW(TAG, "Failed to build INFO");
        return false;
    }

    if (src == SRC_MQTT) {
        // ACK back on MQTT, INFO to BLE
        ok &= send_with(ctx->send_mqtt, ack_json, ack_len);
        ok &= send_with(ctx->send_ble,  info_json, info_len);
    } else if (src == SRC_BLE) {
        // ACK back on BLE, INFO to MQTT
        ok &= send_with(ctx->send_ble,  ack_json, ack_len);
        ok &= send_with(ctx->send_mqtt, info_json, info_len);
    } else {
        // unknown source: you can decide what to do
        ok = false;
    }

    free(ack_json);
    free(info_json);
    return ok;
}
