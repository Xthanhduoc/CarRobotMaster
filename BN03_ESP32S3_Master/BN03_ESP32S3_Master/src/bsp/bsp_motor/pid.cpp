#include "pid.h"

uint16_t PID::PID_Compute(PID_Parameters* params, float setpoint, float current_value) {
    float error = setpoint - current_value;
    params->proportional = params->Kp * error;
    params->integral += params->Ki * error * 0.01; // Tích phân theo thời gian (dt = 0.01s)
    params->derivative = (params->Kd * (error - params->previous_error)) / 0.01;
    params->previous_error = error;

    float output = params->proportional + params->integral + params->derivative;
    
    // Giới hạn output trong khoảng 0-1024
    if (output > 1023) output = 1023;
    if (output < 0) output = 0;

    return static_cast<uint16_t>(output);
}