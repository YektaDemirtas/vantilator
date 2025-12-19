#include "callbacks.h"
#include "fan_control.h"
#include "rgb_led.h"
#include "config.h"
#include "wifi.h"

extern rgb_led_t led;

// void on_fan_state(protocol_src_t src, const protocol_msg_meta_t* meta, int fan_state){
//     fan_enable(fan_state);
// }

void on_fan_speed(protocol_src_t src, const protocol_msg_meta_t* meta, int fan_speed){

    config_save_fan_speed(fan_speed);
    if(fan_speed == 0){
        fan_enable(false);
        fan_set_speed(0);
        return;
    }

    
    fan_set_speed(fan_speed);
    fan_enable(true);
}

// void on_light_state(protocol_src_t src, const protocol_msg_meta_t* meta, int light_state){
//     if(light_state)
//         rgb_enable();
//     else
//         rgb_disable();
// }

void on_light_color(protocol_src_t src, const protocol_msg_meta_t* meta, uint32_t rgb24){
    rgb_set_color(&led, (rgb24 >> 16) & 0xFF, (rgb24 >> 8) & 0xFF, rgb24 & 0xFF);
    config_save_light_color(rgb24);
}

void on_light_brightness(protocol_src_t src, const protocol_msg_meta_t* meta, int brightness){

    config_save_light_brightness(brightness);
    if(brightness == 0){
        rgb_set_brightness(&led, 0);
        rgb_disable();
        return;
    }
    
    rgb_set_brightness(&led, brightness);
    rgb_enable();
}

void on_wifi_info(protocol_src_t src, const protocol_msg_meta_t* meta,const char* wifi_ssid, const char* password){
    config_save_wifi_ssid(wifi_ssid);
    config_save_wifi_password(password);
    set_wifi_credentials(wifi_ssid, password);
    wifi_connect();
}