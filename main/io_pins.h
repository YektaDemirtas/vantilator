#ifndef IO_PINS_H
#define IO_PINS_H

#include "driver/ledc.h"

#define FAN_PWM_PIN       10
#define FAN_FORWARD_PIN   9
#define FAN_REVERSE_PIN   8
#define FAN_PWM_CHANNEL   0
#define FAN_PWM_TIMER     LEDC_TIMER_0

#define RGB_ENABLE_PIN   3
#define RGB_PIN_R        5
#define RGB_PIN_G        6
#define RGB_PIN_B        7
#define RGB_LEDC_MODE    LEDC_LOW_SPEED_MODE
#define RGB_LEDC_TIMER   LEDC_TIMER_1
#define RGB_CHANNEL_R    LEDC_CHANNEL_1
#define RGB_CHANNEL_G    LEDC_CHANNEL_2
#define RGB_CHANNEL_B    LEDC_CHANNEL_3

#define BUTTON_GPIO     4



#endif /* IO_PINS_H */