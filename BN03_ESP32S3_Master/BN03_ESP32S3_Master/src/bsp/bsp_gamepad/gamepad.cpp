#include "gamepad.h"

gamepad_key::GamepadState currentState;

void gamepad_key::Initialize() {
    gamepad_key::begin();
}

void gamepad_key::start_transfer() {
    gamepad_key::task();
}

void gamepad_key::onReceive(const usb_transfer_t *transfer) {
    uint8_t * data = transfer->data_buffer;
    uint8_t doDai = transfer->actual_num_bytes;
    bool coThayDoi = false;

    // Kiểm tra xem tay cầm có kết nối và gửi đủ data không (ít nhất 14 byte vì index lớn nhất là 13)
    if (doDai >= 14) {
        // So sánh với dữ liệu cũ để xem có thay đổi trạng thái (bấm nút/gạt cần) không
        if (doDai != doDaiCu) {
            coThayDoi = true;
        } else {
            for (int i = 0; i < doDai; i++) {
                if (data[i] != duLieuCu[i]) {
                    coThayDoi = true;
                    break;
                }
            }
        }

        // Chỉ xử lý và in ra khi có thao tác mới
        if (coThayDoi) {

            currentState.leftJoyX = (data[L_JOY_X2] << 8) | (data[L_JOY_X1]); 
            currentState.leftJoyY = (data[L_JOY_Y2] << 8) | (data[L_JOY_Y1]);
            currentState.rightJoyX = (data[R_JOY_X1] << 8) | (data[R_JOY_X2]);
            currentState.rightJoyY = (data[R_JOY_Y2] << 8) | (data[R_JOY_Y1]);

            currentState.analogL2 = data[L2];
            currentState.analogR2 = data[R2];
            currentState.buttonsByte2 = data[BYTE_2];
            currentState.buttonsByte3 = data[BYTE_3];
            // In giá trị Analog
            // Serial.printf("L_JOY (X: %d, Y: %d) | R_JOY (X: %d, Y: %d) | L2: %03u | R2: %03u | Nút: ", 
            //                 currentState.leftJoyX, currentState.leftJoyY, currentState.rightJoyX, currentState.rightJoyY, currentState.analogL2, currentState.analogR2);


            // if (data[BYTE_2] & UP)   Serial.print("DPAD_LEN ");
            // if (data[BYTE_2] & DOWN) Serial.print("DPAD_XUONG ");
            // if (data[BYTE_2] & LEFT)  Serial.print("DPAD_TRAI ");
            // if (data[BYTE_2] & RIGHT)  Serial.print("DPAD_PHAI ");
            // if (data[BYTE_2] & START)  Serial.print("NUT_START ");
            // if (data[BYTE_2] & SELECT) Serial.print("NUT_SELECT ");
            // if (data[BYTE_2] & SW_JOY_LEFT)  Serial.print("NUT_JOY_TRAI ");
            // if (data[BYTE_2] & SW_JOY_RIGHT)  Serial.print("NUT_JOY_PHAI ");

            // if (data[BYTE_3] & L1) Serial.print("NUT_L1 ");
            // if (data[BYTE_3] & R1) Serial.print("NUT_R1 ");
            // if (data[BYTE_3] & A)  Serial.print("NUT_A ");
            // if (data[BYTE_3] & B)  Serial.print("NUT_B ");
            // if (data[BYTE_3] & X)  Serial.print("NUT_X ");
            // if (data[BYTE_3] & Y)  Serial.print("NUT_Y ");
            // if (data[BYTE_3] & HOME)  Serial.print("HOME ");
            // Serial.println(); // Xuống dòng khi kết thúc một lần đọc

            // Cập nhật mảng lưu trữ
            for (int i = 0; i < doDai; i++) {
                duLieuCu[i] = data[i];
            }
            doDaiCu = doDai;
        }
    }
}

