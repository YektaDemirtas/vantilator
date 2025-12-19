#include "ota.h"
#include <string.h>
#include "esp_log.h"
#include "esp_https_ota.h"
#include "esp_ota_ops.h"
#include "esp_app_desc.h"
#include "esp_crt_bundle.h"

static const char *TAG = "OTA";

const char *ota_get_running_version(void)
{
    const esp_app_desc_t *desc = esp_app_get_description();
    return desc ? desc->version : "unknown";
}

esp_err_t ota_start(const char *firmware_url)
{
    if (!firmware_url || firmware_url[0] == '\0') {
        return ESP_ERR_INVALID_ARG;
    }

    ESP_LOGI(TAG, "Starting OTA. Current version: %s", ota_get_running_version());
    ESP_LOGI(TAG, "Firmware URL: %s", firmware_url);

    esp_http_client_config_t http_cfg = {
        .url = firmware_url,
        .timeout_ms = 15000,

        // ✅ Use ESP x509 bundle (recommended)
        .crt_bundle_attach = esp_crt_bundle_attach,
    };

    esp_https_ota_config_t ota_cfg = {
        .http_config = &http_cfg,
    };

    esp_err_t err = esp_https_ota(&ota_cfg);
    if (err == ESP_OK) {
        ESP_LOGI(TAG, "OTA successful. Rebooting...");
        esp_restart();
        return ESP_OK;
    }

    ESP_LOGE(TAG, "OTA failed: %s", esp_err_to_name(err));
    return err;
}
