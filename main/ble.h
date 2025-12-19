#ifndef BLE_H
#define BLE_H

#include <stdint.h>
#include "protocol_handler.h"

typedef uint8_t (*ble_data_handler_t)(protocol_src_t src, const char* payload, size_t len);


///Attributes State Machine
enum
{
    BLE_IDX_SVC,

    BLE_IDX_READ_CHAR,
    BLE_IDX_READ_VAL,
    BLE_IDX_READ_DSC_CFG,

    BLE_IDX_WRITE_CHAR,
    BLE_IDX_WRITE_VAL,

    BLE_IDX_NB,
};


void ble_init(void);
void ble_register_data_handler(ble_data_handler_t handler);
bool ble_send_data(const char* data, size_t len);

#endif /* BLE_H */
