#include "encoder.h"
#include "Arduino.h"


static uint8_t pre_stateA = LOW;
static uint8_t pre_stateB = LOW;

Encoder::Encoder(uint8_t pinA, uint8_t pinB): _pinA(pinA), _pinB(pinB) {}

void IRAM_ATTR Encoder::encoder_pulse()
{
    if(this->mode == 4)
    {
        int stateA = digitalRead(_pinA);
        int stateB = digitalRead(_pinB);
        if((pre_stateA == LOW && stateA == HIGH) || (pre_stateA == HIGH && stateA == LOW)) {
            _count++;
        }

        if((pre_stateB == LOW && stateB == HIGH) || (pre_stateB == HIGH && stateB == LOW)) {
            _count++;
        }

        pre_stateA = stateA;
        pre_stateB = stateB;
    }
    else
    {
        _count++;
    }
}

void Encoder::initialize() 
{
    pinMode(_pinA, INPUT_PULLUP);
    pinMode(_pinB, INPUT_PULLUP);
}

void Encoder::attachSingle(uint8_t pin, uint8_t mode) 
{
    attachInterruptArg(digitalPinToInterrupt(pin), [](void* arg) {
        Encoder* enc = static_cast<Encoder*>(arg);
        enc->encoder_pulse();
    }, this, mode);
    this->mode = 1;
}
    
void Encoder::attachHalf(uint8_t pin) 
{
    attachInterruptArg(digitalPinToInterrupt(pin), [](void* arg) {
        Encoder* enc = static_cast<Encoder*>(arg);
        enc->encoder_pulse();
    }, this, CHANGE);
    this->mode = 2;
}

void Encoder::attachFull() 
{   
    attachInterruptArg(digitalPinToInterrupt(_pinA), [](void* arg) {
        Encoder* enc = static_cast<Encoder*>(arg);
        enc->encoder_pulse();
    }, this, CHANGE);

    attachInterruptArg(digitalPinToInterrupt(_pinB), [](void* arg) {
        Encoder* enc = static_cast<Encoder*>(arg);
        enc->encoder_pulse();
    }, this, CHANGE);   
    this->mode = 4;
}

int32_t Encoder::RPM()
{
    return _count;
}

