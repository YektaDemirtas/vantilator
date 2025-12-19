#include "config.h"
#include <string.h>

#include "nvs.h"
#include "nvs_flash.h"
#include "esp_log.h"

static const char *TAG = "CFG_NVS";

/* Namespace + keys */
#define CFG_NAMESPACE   "cfg"

#define KEY_SSID        "wifi_ssid"
#define KEY_PASS        "wifi_pass"
#define KEY_FAN_SPEED   "fan_spd"
#define KEY_LIGHT_COLOR "l_col"
#define KEY_LIGHT_BR    "l_br"

/* Defaults (used if key not found) */
#define DEF_FAN_SPEED       0
#define DEF_LIGHT_COLOR     0xFFFFFF
#define DEF_LIGHT_BRIGHT    0

static esp_err_t nvs_open_cfg(nvs_handle_t *out)
{
    return nvs_open(CFG_NAMESPACE, NVS_READWRITE, out);
}

esp_err_t config_nvs_init(void)
{
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_LOGW(TAG, "NVS init issue (%s). Erasing NVS...", esp_err_to_name(err));
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    return err;
}

/* ------------------- String helpers ------------------- */
static esp_err_t save_string(const char *key, const char *value, size_t max_len)
{
    if (!value) return ESP_ERR_INVALID_ARG;

    size_t len = strnlen(value, max_len + 1);
    if (len == 0 || len > max_len) {
        return ESP_ERR_INVALID_SIZE;
    }

    nvs_handle_t h;
    esp_err_t err = nvs_open_cfg(&h);
    if (err != ESP_OK) return err;

    err = nvs_set_str(h, key, value);
    if (err == ESP_OK) err = nvs_commit(h);

    nvs_close(h);
    return err;
}

static esp_err_t read_string(const char *key, char *out, size_t out_size)
{
    if (!out || out_size == 0) return ESP_ERR_INVALID_ARG;

    nvs_handle_t h;
    esp_err_t err = nvs_open_cfg(&h);
    if (err != ESP_OK) return err;

    size_t required = 0;
    err = nvs_get_str(h, key, NULL, &required);
    if (err == ESP_OK) {
        if (required > out_size) {
            nvs_close(h);
            return ESP_ERR_INVALID_SIZE;
        }
        err = nvs_get_str(h, key, out, &required);
    }

    nvs_close(h);
    return err;
}

/* ------------------- U8 helpers ------------------- */
static esp_err_t save_u8(const char *key, uint8_t v)
{
    nvs_handle_t h;
    esp_err_t err = nvs_open_cfg(&h);
    if (err != ESP_OK) return err;

    err = nvs_set_u8(h, key, v);
    if (err == ESP_OK) err = nvs_commit(h);

    nvs_close(h);
    return err;
}

static esp_err_t read_u8_or_default(const char *key, uint8_t *out, uint8_t def)
{
    if (!out) return ESP_ERR_INVALID_ARG;

    nvs_handle_t h;
    esp_err_t err = nvs_open_cfg(&h);
    if (err != ESP_OK) return err;

    uint8_t v = def;
    esp_err_t get_err = nvs_get_u8(h, key, &v);
    nvs_close(h);

    if (get_err == ESP_ERR_NVS_NOT_FOUND) {
        *out = def;
        return ESP_OK; // treat missing as OK with default
    }
    if (get_err != ESP_OK) return get_err;

    *out = v;
    return ESP_OK;
}

static esp_err_t save_u32(const char *key, uint32_t v)
{
    nvs_handle_t h;
    esp_err_t err = nvs_open_cfg(&h);
    if (err != ESP_OK) return err;

    err = nvs_set_u32(h, key, v);
    if (err == ESP_OK) err = nvs_commit(h);

    nvs_close(h);
    return err;
}

static esp_err_t read_u32_or_default(const char *key, uint32_t *out, uint32_t def)
{
    if (!out) return ESP_ERR_INVALID_ARG;

    nvs_handle_t h;
    esp_err_t err = nvs_open_cfg(&h);
    if (err != ESP_OK) return err;

    uint32_t v = def;
    esp_err_t get_err = nvs_get_u32(h, key, &v);
    nvs_close(h);

    if (get_err == ESP_ERR_NVS_NOT_FOUND) {
        *out = def;
        return ESP_OK;
    }
    if (get_err != ESP_OK) return get_err;

    *out = v;
    return ESP_OK;
}


/* ------------------- Individual APIs ------------------- */

esp_err_t config_save_wifi_ssid(const char *ssid)
{
    return save_string(KEY_SSID, ssid, CFG_SSID_MAX_LEN);
}

esp_err_t config_read_wifi_ssid(char *out, size_t out_size)
{
    return read_string(KEY_SSID, out, out_size);
}

esp_err_t config_save_wifi_password(const char *password)
{
    return save_string(KEY_PASS, password, CFG_PASS_MAX_LEN);
}

esp_err_t config_read_wifi_password(char *out, size_t out_size)
{
    return read_string(KEY_PASS, out, out_size);
}

esp_err_t config_save_fan_speed(uint8_t speed)
{
    return save_u8(KEY_FAN_SPEED, speed);
}

esp_err_t config_read_fan_speed(uint8_t *out_speed)
{
    return read_u8_or_default(KEY_FAN_SPEED, out_speed, DEF_FAN_SPEED);
}

esp_err_t config_save_light_color(uint32_t color)
{
    return save_u32(KEY_LIGHT_COLOR, color);
}

esp_err_t config_read_light_color(uint32_t *out_color)
{
    return read_u32_or_default(KEY_LIGHT_COLOR, out_color, DEF_LIGHT_COLOR);
}

esp_err_t config_save_light_brightness(uint8_t brightness)
{
    return save_u8(KEY_LIGHT_BR, brightness);
}

esp_err_t config_read_light_brightness(uint8_t *out_brightness)
{
    return read_u8_or_default(KEY_LIGHT_BR, out_brightness, DEF_LIGHT_BRIGHT);
}

/* ------------------- Bulk APIs ------------------- */

esp_err_t config_save_all(const device_config_t *cfg)
{
    if (!cfg) return ESP_ERR_INVALID_ARG;

    /* validate strings (allow empty = "unset") */
    if (cfg->ssid[0] != '\0') {
        esp_err_t e = config_save_wifi_ssid(cfg->ssid);
        if (e != ESP_OK) return e;
    }
    if (cfg->password[0] != '\0') {
        esp_err_t e = config_save_wifi_password(cfg->password);
        if (e != ESP_OK) return e;
    }

    /* u8 values */
    esp_err_t err;
    err = config_save_fan_speed(cfg->fan_speed); if (err != ESP_OK) return err;
    err = config_save_light_color(cfg->light_color); if (err != ESP_OK) return err;
    err = config_save_light_brightness(cfg->light_brightness); if (err != ESP_OK) return err;

    return ESP_OK;
}

esp_err_t config_read_all(device_config_t *cfg)
{
    if (!cfg) return ESP_ERR_INVALID_ARG;

    memset(cfg, 0, sizeof(*cfg));

    /* strings: if not found -> keep empty */
    esp_err_t e;

    e = config_read_wifi_ssid(cfg->ssid, sizeof(cfg->ssid));
    if (e != ESP_OK && e != ESP_ERR_NVS_NOT_FOUND) return e;

    e = config_read_wifi_password(cfg->password, sizeof(cfg->password));
    if (e != ESP_OK && e != ESP_ERR_NVS_NOT_FOUND) return e;

    /* u8: missing -> default */
    e = config_read_fan_speed(&cfg->fan_speed); if (e != ESP_OK) return e;
    e = config_read_light_color(&cfg->light_color); if (e != ESP_OK) return e;
    e = config_read_light_brightness(&cfg->light_brightness); if (e != ESP_OK) return e;

    return ESP_OK;
}

/* ------------------- Helpers ------------------- */

bool config_is_wifi_set(void)
{
    char ssid[CFG_SSID_MAX_LEN + 1] = {0};
    if (config_read_wifi_ssid(ssid, sizeof(ssid)) != ESP_OK) return false;
    return ssid[0] != '\0';
}

esp_err_t config_factory_reset(void)
{
    nvs_handle_t h;
    esp_err_t err = nvs_open_cfg(&h);
    if (err != ESP_OK) return err;

    err = nvs_erase_all(h);
    if (err == ESP_OK) err = nvs_commit(h);

    nvs_close(h);
    return err;
}

void print_config(void)
{
    device_config_t cfg;
    esp_err_t err = config_read_all(&cfg);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to read config from NVS (%s)", esp_err_to_name(err));
        return;
    }

    ESP_LOGI(TAG, "Config from NVS: SSID='%s', PASS='%s', FAN=%u, LIGHT_COLOR=%lu, LIGHT_BRIGHT=%u",
             cfg.ssid, cfg.password, cfg.fan_speed, cfg.light_color, cfg.light_brightness);
}