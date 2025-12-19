#include "wifi.h"
#include <string.h>

#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "mqtt.h"


static const char *TAG = "WIFI";

/* WiFi event group */
static EventGroupHandle_t wifi_event_group;
#define WIFI_CONNECTED_BIT BIT0

static esp_netif_t *netif = NULL;
static uint8_t wifi_ready = 0;

/* -------------------- EVENT HANDLER -------------------- */

static void wifi_event_handler(void *arg,
                               esp_event_base_t event_base,
                               int32_t event_id,
                               void *event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        ESP_LOGI(TAG, "WiFi started");
        wifi_ready = 1;
        // esp_wifi_connect();
    }

    else if (event_base == WIFI_EVENT &&
             event_id == WIFI_EVENT_STA_DISCONNECTED) {
        ESP_LOGW(TAG, "WiFi disconnected, retrying...");
        // esp_wifi_connect();
        xEventGroupClearBits(wifi_event_group, WIFI_CONNECTED_BIT);

        mqtt_stop();
    }

    else if (event_base == IP_EVENT &&
             event_id == IP_EVENT_STA_GOT_IP) {

        ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
        ESP_LOGI(TAG, "Got IP: " IPSTR, IP2STR(&event->ip_info.ip));
        xEventGroupSetBits(wifi_event_group, WIFI_CONNECTED_BIT);

        // Start MQTT after getting IP
        // mqtt_init();
        mqtt_start();
    }
}

/* -------------------- INIT -------------------- */

void wifi_init_sta(void)
{
    wifi_event_group = xEventGroupCreate();

    /* Initialize NVS (required for WiFi) */
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES ||
        ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();
        nvs_flash_init();
    }

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    netif = esp_netif_create_default_wifi_sta();
    assert(netif);

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    /* Register events */
    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        WIFI_EVENT,
        ESP_EVENT_ANY_ID,
        &wifi_event_handler,
        NULL,
        NULL));

    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        IP_EVENT,
        IP_EVENT_STA_GOT_IP,
        &wifi_event_handler,
        NULL,
        NULL));

    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_start();

    ESP_LOGI(TAG, "WiFi init done");
}

/* -------------------- CONNECT -------------------- */

void wifi_connect()
{
    esp_wifi_connect();
    ESP_LOGI(TAG, "Connecting to wifi...");
}

/* -------------------- OPTIONAL: WAIT -------------------- */

void wifi_wait_connected(void)
{
    xEventGroupWaitBits(wifi_event_group,
                        WIFI_CONNECTED_BIT,
                        pdFALSE,
                        pdFALSE,
                        portMAX_DELAY);
}

// void wifi_connect(){
//     esp_wifi_connect();
// }

uint8_t is_wifi_connected(){
    EventBits_t bits = xEventGroupGetBits(wifi_event_group);
    return (bits & WIFI_CONNECTED_BIT) != 0;
}

uint8_t is_wifi_ready(){
    return wifi_ready;
}

void set_wifi_credentials(const char *ssid, const char *password){
    wifi_config_t wifi_config = { 0 };

    strncpy((char *)wifi_config.sta.ssid, ssid,
            sizeof(wifi_config.sta.ssid));
    strncpy((char *)wifi_config.sta.password, password,
            sizeof(wifi_config.sta.password));

    wifi_config.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
    wifi_config.sta.pmf_cfg.capable = true;
    wifi_config.sta.pmf_cfg.required = false;

    esp_wifi_disconnect();            // OK even if not connected
    vTaskDelay(pdMS_TO_TICKS(100));   // small delay to let state settle

    esp_wifi_set_config(WIFI_IF_STA, &wifi_config);
}

uint8_t is_wifi_credentials_set(){
    wifi_config_t wifi_config = { 0 };
    esp_wifi_get_config(WIFI_IF_STA, &wifi_config);
    return strlen((char *)wifi_config.sta.ssid) > 0;
}