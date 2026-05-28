#ifndef ENCODER_H
#define ENCODER_H

#include "stdint.h"

class Encoder {
    public:
        Encoder(uint8_t pinA, uint8_t pinB);
        void encoder_pulse();
        void initialize();
        void attachSingle(uint8_t pin, uint8_t mode);
        void attachHalf(uint8_t pin);
        void attachFull();
        int32_t RPM();
        // int32_t get_position();
        // void reset_position();
    private:
        int32_t _count;
        uint8_t mode;
        uint8_t _pinA;
        uint8_t _pinB;
};
#endif