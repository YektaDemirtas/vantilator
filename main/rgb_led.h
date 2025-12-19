#ifndef RGB_LED_H
#define RGB_LED_H

#include <stdint.h>
#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

typedef struct {
    int pin_r;
    int pin_g;
    int pin_b;

    // LEDC config
    int ledc_timer;   // LEDC_TIMER_0..3
    int ledc_mode;    // LEDC_HIGH_SPEED_MODE or LEDC_LOW_SPEED_MODE
    int ch_r;         // LEDC_CHANNEL_0..7
    int ch_g;
    int ch_b;

    uint32_t freq_hz; // e.g. 5000
    uint8_t resolution_bits; // e.g. 10..13 on ESP32 family

    // state
    uint8_t r, g, b;         // 0..255 requested
    uint8_t brightness;      // 0..255
    bool is_on;

    // If your LED is common-anode (active-low), set invert=true
    bool invert;

        // breathe (fade in/out) control
    TaskHandle_t breathe_task;
    volatile bool breathe_stop;
    bool breathe_running;

    // breathe parameters (optional)
    uint8_t breathe_min_percent;   // default 10
    uint8_t breathe_max_percent;   // default 100
    uint16_t breathe_step_delay_ms; // default 30
    uint8_t breathe_step_percent;  // default 1

} rgb_led_t;

int rgb_init(rgb_led_t *led);
int rgb_on(rgb_led_t *led);
int rgb_off(rgb_led_t *led);
int rgb_set_color(rgb_led_t *led, uint8_t r, uint8_t g, uint8_t b);
int rgb_set_brightness(rgb_led_t *led, uint8_t brightness);
int rgb_set(rgb_led_t *led, uint8_t r, uint8_t g, uint8_t b, uint8_t brightness);
// Start/stop breathing
int rgb_breathe_start(rgb_led_t *led);
int rgb_breathe_stop(rgb_led_t *led);
void rgb_enable();
void rgb_disable();

uint8_t get_light_state(void);
uint32_t get_light_color(void);
uint8_t get_light_brightness(void);

#endif /* RGB_H */