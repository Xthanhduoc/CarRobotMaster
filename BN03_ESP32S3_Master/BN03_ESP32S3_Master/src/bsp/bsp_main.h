#ifndef BSP_MAIN_H
#define BSP_MAIN_H

#include "bsp_motor/motor.h"
#include "bsp_motor/encoder.h"
#include "bsp_motor/pid.h"
#include "bsp_periph_ob/bsp_periph.h"
#include "bsp_master/master.h"
#include "bsp_gamepad/gamepad.h"
#include "bsp_BLE_gamepad/BLE_gamepad.h"
// #include "Servo.h"

#define BN02_4Wheels
#define USE_MECANUM_WHEELS
#define USE_ULTRASONIC_SENSOR

#if defined(USE_ULTRASONIC_SENSOR)
#define ECHO_Pin          13
#define TRIGGER_Pin       12
#define max_distance      100
#endif

#define I2C_SDA_PIN 14
#define I2C_SCL_PIN 21
#define TX_PIN      41
#define RX_PIN      42

/* Motor Pins Definitions */
#define MOTOR_E1_Plus_Pin   15
#define MOTOR_E1_Minus_Pin  16
#define MOTOR_E2_Plus_Pin   18
#define MOTOR_E2_Minus_Pin  17
#if defined(BN02_4Wheels)
#define MOTOR_M1_Plus_Pin   4
#define MOTOR_M1_Minus_Pin  5 
#define MOTOR_M2_Plus_Pin   6
#define MOTOR_M2_Minus_Pin  7
#endif

/* Encoder Pins Definitions */
#define ENCODER_E1A_Pin   9
#define ENCODER_E1B_Pin   8
#define ENCODER_E2A_Pin   11
#define ENCODER_E2B_Pin   10
/* I2C Slave Address */
#define ir_controller_slave_address 0x30

void bsp_initialize();
void bsp_car_move_forward(uint8_t pulse);
void bsp_car_move_backward(uint8_t pulse);      
void bsp_car_stop();
void bsp_car_turn_left(uint8_t pulse);  
void bsp_car_turn_right(uint8_t pulse);
void bsp_line_detect_mode();
void bsp_main();
#endif