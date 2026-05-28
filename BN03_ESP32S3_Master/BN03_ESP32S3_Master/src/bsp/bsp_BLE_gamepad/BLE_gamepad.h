#ifndef BLE_GAMEPAD_H
#define BLE_GAMEPAD_H


#include <BLEDevice.h>
#include <BLEScan.h>
#include <BLEClient.h>
#include <BLESecurity.h>
#include <nvs_flash.h>

typedef struct {
    int16_t leftJoyX;
    int16_t leftJoyY;
    int16_t rightJoyX;
    int16_t rightJoyY;
    uint8_t analogL2;
    uint8_t analogR2;
    uint8_t buttonsByte2; // Lưu trạng thái nút từ BYTE 2
    uint8_t buttonsByte3; // Lưu trạng thái nút từ BYTE 3
} BLE_GamepadState;

void BLE_gamepad_initialize();
void BLE_gamepad_getStart();
class MyClientCallback : public BLEClientCallbacks {
  void onConnect(BLEClient* pclient);
  void onDisconnect(BLEClient* pclient);
};

class MyAdvertisedDeviceCallbacks: public BLEAdvertisedDeviceCallbacks {
  void onResult(BLEAdvertisedDevice advertisedDevice);
};

#endif