#ifndef BSP_GAMEPAD_H
#define BSP_GAMEPAD_H

#include "stdint.h"
#include <EspUsbHost.h>
// --- (JOYSTICK ANALOG) ---

const uint8_t L_JOY_X1  = 8; 
const uint8_t L_JOY_X2 = 9;
const uint8_t L_JOY_Y1  = 6;
const uint8_t L_JOY_Y2 = 7;

const uint8_t R_JOY_X1  = 13; 
const uint8_t R_JOY_X2 = 12;
const uint8_t R_JOY_Y1  = 10;
const uint8_t R_JOY_Y2 = 11;

// (BYTE 2)
const uint8_t BYTE_2 = 2; 
const uint8_t UP   = 0x01;
const uint8_t DOWN = 0x02;
const uint8_t LEFT  = 0x04;
const uint8_t RIGHT  = 0x08;
const uint8_t START  = 0x10;
const uint8_t SELECT = 0x20;
const uint8_t SW_JOY_LEFT  = 0x40;
const uint8_t SW_JOY_RIGHT = 0x80;

//(BYTE 3)
const uint8_t BYTE_3 = 3; 
const uint8_t L1 = 0x01;
const uint8_t R1 = 0x02;
const uint8_t A  = 0x10; 
const uint8_t B  = 0x20;
const uint8_t X  = 0x40;
const uint8_t Y  = 0x80;
const uint8_t HOME  = 0x04;

//(BYTE 4 & 5)
const uint8_t L2 = 4; // Trả về lực bóp từ 0x00 đến 0xFF
const uint8_t R2 = 5; // Trả về lực bóp từ 0x00 đến 0xFF

class gamepad_key : public EspUsbHost {
    private:
        uint8_t duLieuCu[20] = {0}; // Mảng lưu trạng thái cũ
        uint8_t doDaiCu = 0;
    public:
        typedef struct {
            int16_t leftJoyX;
            int16_t leftJoyY;
            int16_t rightJoyX;
            int16_t rightJoyY;
            uint8_t analogL2;
            uint8_t analogR2;
            uint8_t buttonsByte2; // Lưu trạng thái nút từ BYTE 2
            uint8_t buttonsByte3; // Lưu trạng thái nút từ BYTE 3
        } GamepadState;
        void Initialize();
        void start_transfer();
        void onReceive(const usb_transfer_t *transfer);
};

#endif