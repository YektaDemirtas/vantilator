#include "fan_control.h"
#include "driver/ledc.h"
#include "driver/gpio.h"
#include "esp_err.h"
#include "esp_log.h"
#include "io_pins.h"
#include "config.h"



static int s_fan_pwm_pin = -1;
static int s_fan_forward_pin = -1;
static int s_fan_reverse_pin = -1;

static int s_fan_state = 0;
static int s_fan_speed = 0;  // 0-100%

void fan_init(int pwm_pin, int forward_pin, int reverse_pin)
{
    s_fan_pwm_pin = pwm_pin;
    s_fan_forward_pin = forward_pin;
    s_fan_reverse_pin = reverse_pin;

    // ----- 1) Configure LEDC timer -----
    ledc_timer_config_t ledc_timer = {
        .speed_mode       = LEDC_LOW_SPEED_MODE,
        .timer_num        = FAN_PWM_TIMER,
        .duty_resolution  = LEDC_TIMER_10_BIT,   // 0–1023
        .freq_hz          = 100,               // 25 kHz (quiet fan)
        .clk_cfg          = LEDC_AUTO_CLK
    };
    ledc_timer_config(&ledc_timer);

    // ----- 2) Configure LEDC channel -----
    ledc_channel_config_t ledc_channel = {
        .speed_mode     = LEDC_LOW_SPEED_MODE,
        .channel        = FAN_PWM_CHANNEL,
        .timer_sel      = FAN_PWM_TIMER,
        .intr_type      = LEDC_INTR_DISABLE,
        .gpio_num       = s_fan_pwm_pin,
        .duty           = 0,  // fan starts at 0% speed
        .hpoint         = 0
    };
    ledc_channel_config(&ledc_channel);

    gpio_reset_pin(s_fan_forward_pin);
    gpio_set_direction(s_fan_forward_pin, GPIO_MODE_OUTPUT);

    gpio_reset_pin(s_fan_reverse_pin);
    gpio_set_direction(s_fan_reverse_pin, GPIO_MODE_OUTPUT);

    gpio_set_level(s_fan_forward_pin, 0);  // fan OFF initially
    gpio_set_level(s_fan_reverse_pin, 0);  // fan OFF initially
}

void fan_set_speed(uint8_t percent)
{
    s_fan_speed = percent;
    percent = 30 + ((percent - 1) * 70.0 / 9.0); // map 1..10 to 30..100
    ESP_LOGI("FAN", "fan_set_speed: %d%%", percent);
    if (percent > 100) percent = 100;
    uint32_t duty = (1023 * percent) / 100;  // 10-bit resolution
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, duty);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
}

void fan_enable(bool on)
{
    ESP_LOGI("FAN", "fan_enable: %s", on ? "ON" : "OFF");
    s_fan_state = on ? 1 : 0;

    if (s_fan_forward_pin >= 0)
        gpio_set_level(s_fan_forward_pin, on ? 1 : 0);
}

uint8_t get_fan_state(void)
{
    return s_fan_state;
}

uint8_t get_fan_speed(void)
{
    return s_fan_speed;
}