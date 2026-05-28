#include "motor.h"
#include "Arduino.h"

Motor::Motor(uint8_t plus_pin, uint8_t minus_pin, uint8_t pwm_plus_channel, uint8_t pwm_minus_channel): _plus_pin(plus_pin), _minus_pin(minus_pin), _pwm_plus_channel(pwm_plus_channel), _pwm_minus_channel(pwm_minus_channel) {}

void Motor::initialize()
{
    ledcSetup(_pwm_plus_channel, 20000, 10); // Configure the PWM channel for PWM output
    ledcAttachPin(_plus_pin, _pwm_plus_channel); // Attach the plus pin to the LEDC channel
    ledcSetup(_pwm_minus_channel, 20000, 10); // Configure the PWM channel for PWM output
    ledcAttachPin(_minus_pin, _pwm_minus_channel); // Attach the minus pin to the LEDC channel
}

void Motor::set_output(uint8_t _pwm_channel, uint16_t _value)
{
    if(_value > MAX_PULSE) 
    {
        _value = MAX_PULSE;
    }
    else if(_value < MIN_PULSE)
    {
        _value = MIN_PULSE;
    }

    ledcWrite(_pwm_channel, _value);
}

void Motor::control(MotorDir _dir, uint16_t _pulse)
{
    if(_dir == FORWARD)
    {
        set_output(_pwm_plus_channel, _pulse);
        set_output(_pwm_minus_channel, LOW);
    }
    else if(_dir == BACKWARD)
    {
        set_output(_pwm_plus_channel, LOW);
        set_output(_pwm_minus_channel, _pulse);
    }
    else if(_dir == STOP)
    {
        set_output(_pwm_plus_channel, _pulse);
        set_output(_pwm_minus_channel, _pulse);
    }
}
