#ifndef FAN_CONTROL_H
#define FAN_CONTROL_H

#include <stdint.h>
#include <stdbool.h>

void fan_init(int pwm_pin, int forward_pin, int reverse_pin);
void fan_set_speed(uint8_t percent);
void fan_enable(bool on);
uint8_t get_fan_state(void);
uint8_t get_fan_speed(void);

#endif /* FAN_CONTROL_H */