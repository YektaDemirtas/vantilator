#ifndef WIFI_H
#define WIFI_H

#include <stdint.h>

void wifi_init_sta(void);
void wifi_connect();
uint8_t is_wifi_connected();
uint8_t is_wifi_ready();
void set_wifi_credentials(const char *ssid, const char *password);
uint8_t is_wifi_credentials_set();
#endif /* WIFI_H */