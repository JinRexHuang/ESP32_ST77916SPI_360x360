#pragma once
#include <Arduino.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLECharacteristic.h>

// Snapshot of the BLE state, safe to copy from the UI task.
struct BtSnapshot {
    bool     initialized;
    bool     advertising;
    bool     connected;
    uint32_t rxBytes;
    uint32_t txBytes;
    uint32_t connects;
    uint32_t disconnects;
    char     name[24];
    char     addr[20];
    char     peer[20];
    char     last[48];
};

// BLE peripheral test model.
//
// Advertises a Nordic-UART-like service:
//   6E400001-B5A3-F393-E0A9-E50E24DCCA9E  service
//   6E400002-...                          RX  (phone writes)
//   6E400003-...                          TX  (device notifies back)
//
// A phone (nRF Connect) connecting and writing text proves that the BLE link
// and the GATT data path are real: the device echoes the same text back as a
// notification and the screen shows the byte count / last message.
class BtModel {
public:
    void begin(const char* name = "ESP32S3-UI");
    void startAdvertising();
    void stopAdvertising();
    void disconnectPeer();

    bool initialized() const { return _initialized; }
    BtSnapshot snapshot();

    // Called from the BLE callbacks (BT task).
    void handleConnect(esp_ble_gatts_cb_param_t* param);
    void handleDisconnect(esp_ble_gatts_cb_param_t* param);
    void handleWrite(std::string& value);

private:
    BLEServer*         _server = nullptr;
    BLECharacteristic* _tx     = nullptr;
    BLECharacteristic* _rx     = nullptr;

    bool     _initialized  = false;
    bool     _advConfigured = false;
    volatile bool _advertising = false;
    volatile bool _connected   = false;

    volatile uint32_t _rxBytes    = 0;
    volatile uint32_t _txBytes    = 0;
    volatile uint32_t _connects   = 0;
    volatile uint32_t _disconnects = 0;

    char _name[24] = {0};
    char _addr[20] = {0};
    char _peer[20] = {0};
    char _last[48] = {0};

    portMUX_TYPE _mux = portMUX_INITIALIZER_UNLOCKED;
};
