idf_component_register(SRCS "protocol_router.c" "callbacks.c" "protocol_handler.c" "button.c" "rgb_led.c" "main.c" 
                            "ble.c" "fan_control.c" "data_handler.c" "rgb_led.c" 
                            "button.c" "protocol_handler.c" "callbacks.c" 
                            "protocol_router.c" "mqtt.c" "wifi.c" "config.c" "ota.c"
                    INCLUDE_DIRS ".")

target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-error=unused-const-variable)