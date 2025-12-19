/*
 * SPDX-FileCopyrightText: 2021-2024 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Unlicense OR CC0-1.0
 */

#include <inttypes.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "esp_system.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "ble.h"
#include "esp_err.h"
#include "data_handler.h"
#include "fan_control.h"
#include "rgb_led.h"
#include "driver/ledc.h"
#include "io_pins.h"
#include "button.h"
#include "mqtt.h"
#include "wifi.h"
#include "config.h"

#define TAG_MAIN "SEC_GATTS_DEMO"

rgb_led_t led = {
    .pin_r = RGB_PIN_R,
    .pin_g = RGB_PIN_G,
    .pin_b = RGB_PIN_B,

    .ledc_mode  = RGB_LEDC_MODE,
    .ledc_timer = RGB_LEDC_TIMER,
    .ch_r = RGB_CHANNEL_R,
    .ch_g = RGB_CHANNEL_G,
    .ch_b = RGB_CHANNEL_B,

    .freq_hz = 200,
    .resolution_bits = 12,
    
    .breathe_min_percent = 0,
    .breathe_max_percent = 100,
    .breathe_step_delay_ms = 50,
    .breathe_step_percent = 4,

    .invert = true, // set true for common-anode active-low
};

void app_main(void)
{
    esp_err_t ret;

    // Initialize NVS.
    ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK( ret );

    rgb_init(&led);
    fan_init(FAN_PWM_PIN, FAN_FORWARD_PIN, FAN_REVERSE_PIN);
    device_config_t cfg;


    ret = config_read_all(&cfg);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG_MAIN, "Failed to read config from NVS (%s)", esp_err_to_name(ret));
    } else {
        print_config();
    }

    if(cfg.fan_speed == 0)
        fan_enable(false);
    else{
        fan_set_speed(cfg.fan_speed);
        fan_enable(true);
    }

    if(cfg.light_brightness == 0){
        rgb_disable();
    }
    else{
        // uint8_t r = (cfg.light_color >> 16) & 0xFF;
        // uint8_t g = (cfg.light_color >> 8) & 0xFF;
        // uint8_t b = (cfg.light_color) & 0xFF;
        rgb_set_color(&led,
                      (cfg.light_color >> 16) & 0xFF,
                      (cfg.light_color >> 8) & 0xFF,
                      (cfg.light_color) & 0xFF);
        rgb_set_brightness(&led, cfg.light_brightness);
        // rgb_set(&led, r, g, b, cfg.light_brightness);
        rgb_enable();
    }

    if(config_is_wifi_set()){
        set_wifi_credentials(cfg.ssid, cfg.password);
    }

    ble_init();
    ble_register_data_handler(incoming_data_handler);
      // PWM pin, Enable pin
    // fan_enable(false);
    // fan_set_speed(5);  // 50% speed

    // rgb_init(&led);
    // rgb_set(&led, 0, 255, 0, 50); // red, ~100% brightness
    // rgb_on(&led);
    // rgb_enable();

    
    wifi_init_sta();
    mqtt_init();
    // vTaskDelay(pdMS_TO_TICKS(2000)); // wait for wifi init
    // while(is_wifi_ready() == false){
    //     vTaskDelay(pdMS_TO_TICKS(500));
    // }
    // set_wifi_credentials("Yekta", "444455555");

    

    xTaskCreate(button_task, "button_task", 3072, &led, 6, NULL);

    while(1){
        // ESP_LOGI("MAIN", "Free heap: %lu bytes", esp_get_free_heap_size());
        vTaskDelay(pdMS_TO_TICKS(3000));
        if(is_wifi_connected() == false && is_wifi_credentials_set()){
            ESP_LOGW("MAIN", "WiFi not connected, attempting to reconnect...");
            wifi_connect();
        }
        print_config();
    }
}
