#ifndef MOTOR_H
#define MOTOR_H

#include "stdlib.h"
#include "stdint.h"

#define MAX_PULSE  1024
#define MIN_PULSE  0

typedef enum {
    FORWARD,
    BACKWARD,
    STOP
}MotorDir;

class Motor{
    public:
        Motor(uint8_t plus_pin, uint8_t minus_pin, uint8_t pwm_plus_channel, uint8_t pwm_minus_channel); 
        void initialize();
        void set_output(uint8_t pwm_channel, uint16_t value);
        void control(MotorDir _dir, uint16_t _pulse);
    private:
        uint8_t _pwm_plus_channel;
        uint8_t _pwm_minus_channel;
        uint8_t _plus_pin;
        uint8_t _minus_pin;
};

#endif