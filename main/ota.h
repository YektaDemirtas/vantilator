#ifndef OTA_H
#define OTA_H

#include "esp_err.h"

esp_err_t ota_start(const char *firmware_url);

// Optional helpers
const char *ota_get_running_version(void);
esp_err_t ota_mark_app_valid(void);

#endif
