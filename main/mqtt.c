#include "esp_log.h"
#include "mqtt_client.h"
#include "data_handler.h"
#include "esp_crt_bundle.h"

static const char *TAG = "MQTT";

esp_mqtt_client_handle_t client = NULL;

char* subscribe_topic = "device/vantilator/request";
char* publish_topic = "device/vantilator/response";

static void mqtt_event_handler(void *handler_args,
                               esp_event_base_t base,
                               int32_t event_id,
                               void *event_data)
{
    esp_mqtt_event_handle_t event = event_data;
    esp_mqtt_client_handle_t client = event->client;

    switch (event_id) {

    case MQTT_EVENT_CONNECTED:
        ESP_LOGI("mqtt_event_handler", "MQTT connected");

        // Subscribe
        esp_mqtt_client_subscribe(client, subscribe_topic, 1);
        send_config_info(SRC_MQTT);

        break;

    case MQTT_EVENT_DATA:
        ESP_LOGI("mqtt_event_handler", "MQTT data received");
        printf("TOPIC: %.*s\n", event->topic_len, event->topic);
        printf("DATA : %.*s\n", event->data_len, event->data);
        incoming_data_handler(SRC_MQTT, event->data, event->data_len);
        break;

    case MQTT_EVENT_DISCONNECTED:
        ESP_LOGI("mqtt_event_handler", "MQTT disconnected");
        break;

    default:
        break;
    }
}

void mqtt_init(void)
{
    esp_mqtt_client_config_t mqtt_cfg = {
        // .broker.address.uri = "mqtts://ce06a30658854cf6a2f22a1d64dbf8f2.s1.eu.hivemq.cloud:8883",
        // Example: mqtt://192.168.1.50:1883
        .broker.address.uri = "mqtt://broker.emqx.io:1883",
        // .credentials.username = "fancontrol",
        // .credentials.authentication.password = "Test.123",
        // .credentials.client_id = "vantilator",
        .session.keepalive = 60,
        // .broker.verification.crt_bundle_attach = esp_crt_bundle_attach,


    };

    client = esp_mqtt_client_init(&mqtt_cfg);

    if(client == NULL) {
        ESP_LOGE("mqtt_init", "Failed to initialize MQTT client");
        return;
    }

    esp_mqtt_client_register_event(
        client,
        ESP_EVENT_ANY_ID,
        mqtt_event_handler,
        NULL);

    
}

void mqtt_start(void)
{
    esp_mqtt_client_start(client);
}

bool mqtt_publish(const char* data, size_t len)
{
    int ret = -1;
    ESP_LOGI("mqtt_publish", "Publishing MQTT message to topic %s: %.*s", publish_topic, (int)len, data);
    if (client) {
        ret =esp_mqtt_client_publish(client, publish_topic, data, len, 1, 0);
    } else {
        ESP_LOGE("mqtt_publish", "MQTT client not initialized");
    }

    return ret == 0;
}

void mqtt_stop(void)
{
    if (client) {
        esp_mqtt_client_stop(client);
        // esp_mqtt_client_destroy(client);
        // client = NULL;
    }
}
