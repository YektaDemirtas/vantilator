#ifndef MQTT_H
#define MQTT_H

#include <stdbool.h>
#include <stddef.h>

void mqtt_init(void);
void mqtt_start(void);
bool mqtt_publish(const char* data, size_t len);
void mqtt_stop(void);

#endif /* MQTT_H */