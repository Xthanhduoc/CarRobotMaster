#include "BLE_gamepad.h"
#include "Arduino.h"

const String targetDeviceName = "BN_GAMEPAD_V1"; 
const int LED_PIN = 2; // Chân D2 (LED tích hợp)

static BLEUUID hidServiceUUID("1812"); 
static BLEUUID reportCharUUID("2A4D"); 

static bool doConnect = false;
static bool connected = false;
static bool doScan = false;
static BLEAdvertisedDevice* myDevice;
BLE_GamepadState BLEState;

static void notifyCallback(BLERemoteCharacteristic* pBLERemoteCharacteristic, uint8_t* pData, size_t length, bool isNotify) {
    // Tự động tìm mốc chuẩn (với tay cầm của bạn length luôn là 15)
    int offset = length - 15; 
    if (offset < 0) return; // Bỏ qua nếu gói tin bị lỗi/thiếu byte

    // --- BƯỚC 1: ĐỌC DỮ LIỆU THÔ ---
    uint16_t buttons_raw = pData[offset + 0] | (pData[offset + 1] << 8);
    uint8_t dpad_raw     = pData[offset + 14]; // Byte cuối cùng

    // Đọc chính xác 6 trục 16-bit
    int16_t lx_raw = (int16_t)(pData[offset + 2] | (pData[offset + 3] << 8));
    int16_t ly_raw = (int16_t)(pData[offset + 4] | (pData[offset + 5] << 8));
    int16_t rx_raw = (int16_t)(pData[offset + 6] | (pData[offset + 7] << 8));
    int16_t ry_raw = (int16_t)(pData[offset + 8] | (pData[offset + 9] << 8));
    int16_t l2_raw = (int16_t)(pData[offset + 10] | (pData[offset + 11] << 8)); 
    int16_t r2_raw = (int16_t)(pData[offset + 12] | (pData[offset + 13] << 8)); 

    // --- BƯỚC 2: PHỤC HỒI D-PAD ---
    uint8_t dpad_val = 0;
    switch(dpad_raw) {
        case 1: dpad_val = (1 << 0); break; // UP (0x01)
        case 2: dpad_val = (1 << 0) | (1 << 3); break; // UP_RIGHT
        case 3: dpad_val = (1 << 3); break; // RIGHT
        case 4: dpad_val = (1 << 1) | (1 << 3); break; // DOWN_RIGHT
        case 5: dpad_val = (1 << 1); break; // DOWN
        case 6: dpad_val = (1 << 1) | (1 << 2); break; // DOWN_LEFT
        case 7: dpad_val = (1 << 2); break; // LEFT
        case 8: dpad_val = (1 << 0) | (1 << 2); break; // UP_LEFT
        default: dpad_val = 0; break;
    }

    // --- BƯỚC 3: ĐIỀU KHIỂN LED D2 ---
    if (dpad_val == 0x01) {
        digitalWrite(LED_PIN, HIGH); // Bật LED khi bấm phím UP
    } else {
        digitalWrite(LED_PIN, LOW);  // Tắt LED khi nhả phím
    }

    // --- BƯỚC 4: PHỤC HỒI BUTTONS VÀ MISC ---
    uint16_t btns_val = 0;
    if (buttons_raw & (1 << 0))  btns_val |= (1 << 0); // SQR
    if (buttons_raw & (1 << 1))  btns_val |= (1 << 1); // X 
    if (buttons_raw & (1 << 2))  btns_val |= (1 << 2); // O 
    if (buttons_raw & (1 << 3))  btns_val |= (1 << 3); // TRI 
    if (buttons_raw & (1 << 4))  btns_val |= (1 << 4); // L1 
    if (buttons_raw & (1 << 5))  btns_val |= (1 << 5); // R1 
    if (buttons_raw & (1 << 10)) btns_val |= (1 << 6); // L3 
    if (buttons_raw & (1 << 11)) btns_val |= (1 << 7); // R3 

    uint8_t misc_val = 0;
    if (buttons_raw & (1 << 12)) misc_val |= (1 << 0); // MODE

    // --- BƯỚC 5: LẤY DỮ LIỆU TRỤC CHUẨN ---
    BLEState.leftJoyX = lx_raw;
    BLEState.leftJoyY = ly_raw;
    BLEState.rightJoyX = rx_raw;
    BLEState.rightJoyY = ry_raw;

    // Ép cứng L2 (Brake) và R2 (Throttle) về đúng 2 mức -511 và 510
    int16_t valL2 = (l2_raw > 0) ? 510 : -511;
    int16_t valR2 = (r2_raw > 0) ? 510 : -511;

    // --- BƯỚC 6: XUẤT LOG ---
    Serial.printf("idx=0, dpad: 0x%02X, buttons: 0x%04X, axis L: %4d, %4d, axis R: %4d, %4d, brake: %4d, throttle: %4d, misc: 0x%02X\n",
                  dpad_val, btns_val, BLEState.leftJoyX, BLEState.leftJoyY, BLEState.rightJoyX, BLEState.rightJoyY, valL2, valR2, misc_val);
}

void BLE_gamepad_initialize()
{
    nvs_flash_erase(); 
    nvs_flash_init();
    BLEDevice::init("");

    BLESecurity *pSecurity = new BLESecurity();
    pSecurity->setAuthenticationMode(ESP_LE_AUTH_REQ_SC_BOND); 
    pSecurity->setCapability(ESP_IO_CAP_NONE);                 
    pSecurity->setInitEncryptionKey(ESP_BLE_ENC_KEY_MASK | ESP_BLE_ID_KEY_MASK);

    BLEScan* pBLEScan = BLEDevice::getScan();
    pBLEScan->setAdvertisedDeviceCallbacks(new MyAdvertisedDeviceCallbacks());
    pBLEScan->setInterval(1349);
    pBLEScan->setWindow(449);
    pBLEScan->setActiveScan(true);

    pBLEScan->start(0, false); 
}

void MyClientCallback::onConnect(BLEClient* pclient) {
    connected = true;
    Serial.println("\n[HỆ THỐNG] >>> ĐÃ KẾT NỐI VỚI TAY CẦM! <<<");
}

void MyClientCallback::onDisconnect(BLEClient* pclient) {
    connected = false;
    digitalWrite(LED_PIN, LOW); // Đảm bảo LED tắt khi mất kết nối
    Serial.println("\n[HỆ THỐNG] >>> MẤT KẾT NỐI! ĐANG QUÉT LẠI... <<<");
    BLEDevice::getScan()->start(0); 
}

bool connectToServer() {
    static BLEClient* pClient = nullptr;
    if (pClient == nullptr) {
        pClient = BLEDevice::createClient();
        pClient->setClientCallbacks(new MyClientCallback());
    }

    if (!pClient->connect(myDevice)) return false;

    // Đợi 1 giây để lớp Security (Bonding) của HID kịp đồng bộ
    Serial.println("[HỆ THỐNG] Đã kết nối vật lý. Chờ 1 giây đồng bộ bảo mật HID...");
    delay(1000); 

    BLERemoteService* pRemoteService = pClient->getService(hidServiceUUID);
    if (pRemoteService == nullptr) {
      pClient->disconnect();
      return false;
    }

    bool hasRegistered = false;
    std::map<uint16_t, BLERemoteCharacteristic*>* mapCharacteristics = pRemoteService->getCharacteristicsByHandle();

    for (auto& kv : *mapCharacteristics) {
        BLERemoteCharacteristic* pChar = kv.second;

        if (pChar->getUUID().toString() == reportCharUUID.toString() && pChar->canNotify()) {
            pChar->registerForNotify(notifyCallback);
            hasRegistered = true;
        }
    }

    if (!hasRegistered) {
      Serial.println("[LỖI] Không tìm thấy cổng dữ liệu hợp lệ!");
      pClient->disconnect();
      return false;
    }

    Serial.println("[HỆ THỐNG] Đăng ký nhận dữ liệu thành công! Bắt đầu truyền...");
    return true;
}


void MyAdvertisedDeviceCallbacks::onResult(BLEAdvertisedDevice advertisedDevice) {
    if (advertisedDevice.getName() == targetDeviceName.c_str()) {
        Serial.println("\n[HỆ THỐNG] Đã bắt được sóng tay cầm BAC NAM!");
        BLEDevice::getScan()->stop(); 
        myDevice = new BLEAdvertisedDevice(advertisedDevice);
        doConnect = true; 
        doScan = false;
    }
}

void BLE_gamepad_getStart()
{
    if (doConnect) {
        if (!connectToServer()) {
            BLEDevice::getScan()->start(0);
        }
        doConnect = false;
    }
}