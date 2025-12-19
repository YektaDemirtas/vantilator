#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "button.h"
#include "rgb_led.h"
#include "io_pins.h"

#define BTN_ACTIVE_LEVEL    1          // pressed reads 0 (pull-up)
#define LONG_PRESS_MS       10000
#define POLL_MS             20
#define DEBOUNCE_MS         60

static const char *TAG = "BTN";

void button_task(void *arg)
{
    rgb_led_t *led = (rgb_led_t *)arg;

    // Button GPIO init (pull-up, active-low)
    gpio_config_t io = {
        .pin_bit_mask = 1ULL << BUTTON_GPIO,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    gpio_config(&io);

    int stable_level = gpio_get_level(BUTTON_GPIO);
    int last_sample  = stable_level;
    int stable_ms    = 0;

    int pressed = 0;
    int press_ms = 0;
    int triggered = 0;

    while (1) {
        int sample = gpio_get_level(BUTTON_GPIO);

        // debounce: require DEBOUNCE_MS stable
        if (sample == last_sample) {
            if (stable_ms < DEBOUNCE_MS) stable_ms += POLL_MS;
            if (stable_ms >= DEBOUNCE_MS) stable_level = sample;
        } else {
            stable_ms = 0;
            last_sample = sample;
        }

        int is_pressed = (stable_level == BTN_ACTIVE_LEVEL);

        if (is_pressed) {
            if (!pressed) {
                pressed = 1;
                press_ms = 0;
                triggered = 0;
                ESP_LOGI(TAG, "pressed");
            } else {
                if (press_ms < LONG_PRESS_MS) press_ms += POLL_MS;

                if (!triggered && press_ms >= LONG_PRESS_MS) {
                    triggered = 1;
                    ESP_LOGI(TAG, "long press -> start fade-in");
                    // Start fade task (don’t block button loop)
                    if(led->breathe_running == false)
                        rgb_breathe_start(led);
                }
            }
        } else {
            if (pressed) {
                ESP_LOGI(TAG, "released (held %d ms)", press_ms);
            }
            pressed = 0;
            press_ms = 0;
            triggered = 0;
        }

        vTaskDelay(pdMS_TO_TICKS(POLL_MS));
    }
}
