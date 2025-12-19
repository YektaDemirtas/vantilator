#ifndef CONFIG_H
#define CONFIG_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#define CFG_SSID_MAX_LEN      32
#define CFG_PASS_MAX_LEN      64

typedef struct {
    char ssid[CFG_SSID_MAX_LEN + 1];
    char password[CFG_PASS_MAX_LEN + 1];
    uint8_t fan_speed;
    uint32_t light_color;
    uint8_t light_brightness;
} device_config_t;

/* Init (call once at boot). Safe to call multiple times. */
esp_err_t config_nvs_init(void);

/* ---- Individual setters/getters ---- */
esp_err_t config_save_wifi_ssid(const char *ssid);
esp_err_t config_read_wifi_ssid(char *out, size_t out_size);

esp_err_t config_save_wifi_password(const char *password);
esp_err_t config_read_wifi_password(char *out, size_t out_size);

esp_err_t config_save_fan_speed(uint8_t speed);
esp_err_t config_read_fan_speed(uint8_t *out_speed);

esp_err_t config_save_light_color(uint32_t color);
esp_err_t config_read_light_color(uint32_t *out_color);

esp_err_t config_save_light_brightness(uint8_t brightness);
esp_err_t config_read_light_brightness(uint8_t *out_brightness);

/* ---- Bulk read/write ---- */
esp_err_t config_save_all(const device_config_t *cfg);
esp_err_t config_read_all(device_config_t *cfg);

void print_config(void);

/* Optional helpers */
bool config_is_wifi_set(void);
esp_err_t config_factory_reset(void);

#ifdef __cplusplus
}
#endif

#endif
