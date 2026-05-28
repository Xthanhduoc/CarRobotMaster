#ifndef MODE_CONFIG_H
#define MODE_CONFIG_H

typedef enum {
    gamepad_control,
    ble_gamepad_control,
    ir_control,
    cling_obstacle,
    detect_obstacle
}car_mode_t;

#endif // MODE_CONFIG_H