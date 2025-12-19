#include "rgb_led.h"

#include "esp_err.h"
#include "driver/ledc.h"
#include "io_pins.h"
#include "esp_log.h"
#include "config.h"

static uint8_t s_led_brightness = 0;
static uint8_t s_led_enable = 0;

static inline uint32_t duty_max(uint8_t resolution_bits) {
    return (1u << resolution_bits) - 1u;
}

// Map 0..255 -> 0..duty_max with integer math
static uint32_t scale_u8_to_duty(uint8_t v, uint8_t resolution_bits) {
    uint32_t max = duty_max(resolution_bits);
    return (uint32_t)v * max / 255u;
}

// Apply stored r,g,b with stored brightness and on/off state
static esp_err_t rgb_apply(rgb_led_t *led) {
    if (!led) return ESP_ERR_INVALID_ARG;

    uint8_t percent = led->is_on ? led->brightness : 0;

    // scale by percentage
    uint8_t r = (uint16_t)led->r * percent / 100u;
    uint8_t g = (uint16_t)led->g * percent / 100u;
    uint8_t b = (uint16_t)led->b * percent / 100u;

    uint32_t dr = scale_u8_to_duty(r, led->resolution_bits);
    uint32_t dg = scale_u8_to_duty(g, led->resolution_bits);
    uint32_t db = scale_u8_to_duty(b, led->resolution_bits);

    if (led->invert) {
        uint32_t max = duty_max(led->resolution_bits);
        dr = max - dr;
        dg = max - dg;
        db = max - db;
    }

    ledc_set_duty(led->ledc_mode, led->ch_r, dr);
    ledc_update_duty(led->ledc_mode, led->ch_r);

    ledc_set_duty(led->ledc_mode, led->ch_g, dg);
    ledc_update_duty(led->ledc_mode, led->ch_g);

    ledc_set_duty(led->ledc_mode, led->ch_b, db);
    ledc_update_duty(led->ledc_mode, led->ch_b);

    return ESP_OK;
}

static esp_err_t config_channel(int gpio, int mode, int channel, int timer) {
    ledc_channel_config_t ch = {
        .gpio_num   = gpio,
        .speed_mode = mode,
        .channel    = channel,
        .intr_type  = LEDC_INTR_DISABLE,
        .timer_sel  = timer,
        .duty       = 0,
        .hpoint     = 0,
    };
    return ledc_channel_config(&ch);
}

int rgb_init(rgb_led_t *led) {
    if (!led) return ESP_ERR_INVALID_ARG;

    // default state if caller didn't set
    if (led->freq_hz == 0) led->freq_hz = 5000;
    if (led->resolution_bits == 0) led->resolution_bits = 12;
    led->brightness = 100;
    led->is_on = false;
    led->r = led->g = led->b = 0;

    ledc_timer_config_t tcfg = {
        .speed_mode      = led->ledc_mode,
        .duty_resolution = (ledc_timer_bit_t)led->resolution_bits,
        .timer_num       = led->ledc_timer,
        .freq_hz         = led->freq_hz,
        .clk_cfg         = LEDC_AUTO_CLK,
    };
    
    ledc_timer_config(&tcfg);

    config_channel(led->pin_r, led->ledc_mode, led->ch_r, led->ledc_timer);
    config_channel(led->pin_g, led->ledc_mode, led->ch_g, led->ledc_timer);
    config_channel(led->pin_b, led->ledc_mode, led->ch_b, led->ledc_timer);

    gpio_reset_pin(RGB_ENABLE_PIN);
    gpio_set_direction(RGB_ENABLE_PIN, GPIO_MODE_OUTPUT);
    gpio_set_level(RGB_ENABLE_PIN, 0);
    // apply "off" (brightness=0 because is_on=false)
    return rgb_apply(led);
}

int rgb_on(rgb_led_t *led) {
    ESP_LOGI("RGB", "rgb_on");
    if (!led) return ESP_ERR_INVALID_ARG;
    led->is_on = true;
    return rgb_apply(led);
}

int rgb_off(rgb_led_t *led) {
    ESP_LOGI("RGB", "rgb_off");
    if (!led) return ESP_ERR_INVALID_ARG;
    led->is_on = false;
    return rgb_apply(led);
}

int rgb_set_color(rgb_led_t *led, uint8_t r, uint8_t g, uint8_t b) {
    ESP_LOGI("RGB", "rgb_set_color R:%d G:%d B:%d", r, g, b);
    if (!led) return ESP_ERR_INVALID_ARG;
    led->r = r; led->g = g; led->b = b;
    return rgb_apply(led);
}

int rgb_set_brightness(rgb_led_t *led, uint8_t brightness) {
    if (!led) return ESP_ERR_INVALID_ARG;
    s_led_brightness = brightness;
    brightness = 20 * brightness; // map 0..5 to 10..100
    ESP_LOGI("RGB", "rgb_set_brightness %d", brightness);

    if (brightness < 0)  brightness = 0;
    if (brightness > 100) brightness = 100;

    led->brightness = brightness;
    return rgb_apply(led);
}

int rgb_set(rgb_led_t *led,
            uint8_t r,
            uint8_t g,
            uint8_t b,
            uint8_t brightness) {
    if (!led) return ESP_ERR_INVALID_ARG;

    if (brightness < 10)  brightness = 10;
    if (brightness > 100) brightness = 100;

    led->r = r;
    led->g = g;
    led->b = b;
    led->brightness = brightness;

    return rgb_apply(led);
}

static void rgb_breathe_task(void *arg)
{
    rgb_led_t *led = (rgb_led_t *)arg;

    led->breathe_running = true;
    led->breathe_stop = false;

    // Ensure reasonable defaults
    uint8_t minp = (led->breathe_min_percent < 0) ? 0 : led->breathe_min_percent;
    uint8_t maxp = (led->breathe_max_percent > 100) ? 100 : led->breathe_max_percent;
    if (maxp < minp) { uint8_t t = minp; minp = maxp; maxp = t; }

    uint8_t step = (led->breathe_step_percent == 0) ? 1 : led->breathe_step_percent;
    uint16_t dly = (led->breathe_step_delay_ms == 0) ? 30 : led->breathe_step_delay_ms;

    // Keep LED on while breathing
    led->is_on = true;

    while (!led->breathe_stop) {
        // Fade in
        for (uint8_t p = minp; p <= maxp && !led->breathe_stop; p = (uint8_t)(p + step)) {
            led->brightness = p;   // percent 10..100
            rgb_apply(led);        // internal apply
            vTaskDelay(pdMS_TO_TICKS(dly));
            if (p > (uint8_t)(255 - step)) break; // safety (though p<=100)
        }

        // Fade out
        for (int p = maxp; p >= (int)minp && !led->breathe_stop; p -= step) {
            led->brightness = (uint8_t)p;
            rgb_apply(led);
            vTaskDelay(pdMS_TO_TICKS(dly));
        }
    }

    led->breathe_running = false;
    led->breathe_task = NULL;
    vTaskDelete(NULL);
}

int rgb_breathe_start(rgb_led_t *led)
{
    ESP_LOGI("RGB", "rgb_breathe_start");
    if (!led) return ESP_ERR_INVALID_ARG;

    // already running
    if (led->breathe_task != NULL) return ESP_OK;

    led->breathe_stop = false;
    BaseType_t ok = xTaskCreate(rgb_breathe_task, "rgb_breathe", 2048, led, 5, &led->breathe_task);
    return (ok == pdPASS) ? ESP_OK : ESP_FAIL;
}

int rgb_breathe_stop(rgb_led_t *led)
{
    ESP_LOGI("RGB", "rgb_breathe_stop");
    if (!led) return ESP_ERR_INVALID_ARG;

    if (led->breathe_task == NULL) return ESP_OK;

    // Signal the task to exit
    led->breathe_stop = true;

    // Optionally wait a short time for it to clear handle (non-blocking style: skip wait)
    // Here’s a small wait (safe + simple):
    for (int i = 0; i < 50; i++) { // ~500ms
        if (led->breathe_task == NULL) break;
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    return ESP_OK;
}

void rgb_enable(){
    ESP_LOGI("RGB", "rgb_enable");
    gpio_set_level(RGB_ENABLE_PIN, 1);
    s_led_enable = 1;
    extern rgb_led_t led;
    rgb_on(&led);
}

void rgb_disable(){
    ESP_LOGI("RGB", "rgb_disable");
    gpio_set_level(RGB_ENABLE_PIN, 0);
    s_led_enable = 0;
    extern rgb_led_t led;
    rgb_off(&led);
}

uint8_t get_light_state(void){
    // Return 1=on, 0=off
    return s_led_enable;
}

uint32_t get_light_color(void){
    // Return color as 0xRRGGBB
    extern rgb_led_t led;
    return ((uint32_t)led.r << 16) | ((uint32_t)led.g << 8) | (uint32_t)led.b;
}

uint8_t get_light_brightness(void){
    // Return brightness as 0..255
    return s_led_brightness;
}