#ifndef PID_H
#define PID_H

#include "stdint.h"

class PID {
public:
    typedef struct {
        float Kp;
        float Ki;
        float Kd;
        float proportional;
        float integral;
        float derivative;
        float previous_error;
    } PID_Parameters;

    uint16_t PID_Compute(PID_Parameters* params, float setpoint, float current_value);
};


#endif // PID_H