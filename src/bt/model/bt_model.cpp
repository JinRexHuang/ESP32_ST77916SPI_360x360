#include "bt_model.h"
#include <BLEUtils.h>
#include <BLE2902.h>
#include <BLESecurity.h>
#include <cstring>
#include <cstdio>

static const char* SERVICE_UUID = "6E400001-B5A3-F393-E0A9-E50E24DCCA9E";
static const char* RX_UUID      = "6E400002-B5A3-F393-E0A9-E50E24DCCA9E";
static const char* TX_UUID      = "6E400003-B5A3-F393-E0A9-E50E24DCCA9E";

// ---------------------------------------------------------------------------
// BLE callbacks (run in the BT task; never touch LVGL here)
// ---------------------------------------------------------------------------
class BtServerCb : public BLEServerCallbacks {
public:
    explicit BtServerCb(BtModel* m) : _m(m) {}
    void onConnect(BLEServer*, esp_ble_gatts_cb_param_t* param) override {
        _m->handleConnect(param);
    }
    void onDisconnect(BLEServer*, esp_ble_gatts_cb_param_t* param) override {
        _m->handleDisconnect(param);
    }
private:
    BtModel* _m;
};

class BtRxCb : public BLECharacteristicCallbacks {
public:
    explicit BtRxCb(BtModel* m) : _m(m) {}
    void onWrite(BLECharacteristic* c) override {
        std::string v = c->getValue();
        _m->handleWrite(v);
    }
private:
    BtModel* _m;
};

// ---------------------------------------------------------------------------
void BtModel::begin(const char* name)
{
    if (_initialized) return;

    strncpy(_name, name, sizeof(_name) - 1);
    BLEDevice::init(_name);
    BLEDevice::setMTU(247);

    // The phone must be able to connect without pairing/bonding. Without this
    // some phones start SMP pairing, show "pairing succeeded" and then drop the
    // link because the peripheral has no bond storage.
    BLESecurity* sec = new BLESecurity();
    sec->setCapability(ESP_IO_CAP_NONE);
    sec->setAuthenticationMode(ESP_LE_AUTH_NO_BOND);
    sec->setInitEncryptionKey(0);
    sec->setRespEncryptionKey(0);

    _server = BLEDevice::createServer();
    _server->setCallbacks(new BtServerCb(this));

    BLEService* svc = _server->createService(SERVICE_UUID);

    _rx = svc->createCharacteristic(
        RX_UUID, BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR);
    _rx->setCallbacks(new BtRxCb(this));

    _tx = svc->createCharacteristic(TX_UUID, BLECharacteristic::PROPERTY_NOTIFY);
    _tx->addDescriptor(new BLE2902());

    svc->start();

    String a = BLEDevice::getAddress().toString().c_str();
    strncpy(_addr, a.c_str(), sizeof(_addr) - 1);

    _initialized = true;
    startAdvertising();
}

void BtModel::startAdvertising()
{
    if (!_initialized) return;

    BLEAdvertising* adv = BLEDevice::getAdvertising();
    if (!_advConfigured) {
        adv->addServiceUUID(SERVICE_UUID);
        adv->setScanResponse(true);
        adv->setMinPreferred(0x06);
        adv->setMinPreferred(0x12);
        _advConfigured = true;
    }
    adv->start();
    _advertising = true;
}

void BtModel::stopAdvertising()
{
    if (!_initialized) return;
    BLEDevice::getAdvertising()->stop();
    _advertising = false;
}

void BtModel::disconnectPeer()
{
    if (_initialized && _connected) {
        _server->disconnect(_server->getConnId());
    }
}

void BtModel::handleConnect(esp_ble_gatts_cb_param_t* param)
{
    portENTER_CRITICAL(&_mux);
    _connected   = true;
    _advertising = false;
    _connects++;
    if (param) {
        const uint8_t* b = param->connect.remote_bda;
        snprintf(_peer, sizeof(_peer), "%02X:%02X:%02X:%02X:%02X:%02X",
                 b[5], b[4], b[3], b[2], b[1], b[0]);
    }
    portEXIT_CRITICAL(&_mux);

    Serial.printf("[ble] connected, heap=%u\n", (unsigned)ESP.getFreeHeap());
}

void BtModel::handleDisconnect(esp_ble_gatts_cb_param_t* param)
{
    portENTER_CRITICAL(&_mux);
    _connected = false;
    _disconnects++;
    _peer[0] = 0;
    portEXIT_CRITICAL(&_mux);

    Serial.printf("[ble] disconnected, reason=0x%02X, heap=%u\n",
                  param ? param->disconnect.reason : 0,
                  (unsigned)ESP.getFreeHeap());

    // Do not restart advertising inside the BLE callback; the presenter's
    // 200 ms tick does it after the stack has finished tearing the link down.
}

void BtModel::handleWrite(std::string& value)
{
    size_t n = value.size();
    if (n > sizeof(_last) - 1) n = sizeof(_last) - 1;

    portENTER_CRITICAL(&_mux);
    _rxBytes += value.size();
    memcpy(_last, value.data(), n);
    _last[n] = 0;
    portEXIT_CRITICAL(&_mux);

    if (_tx) {
        _tx->setValue((uint8_t*)value.data(), value.size());
        _tx->notify();
        _txBytes += value.size();
    }
}

BtSnapshot BtModel::snapshot()
{
    BtSnapshot s = {};
    portENTER_CRITICAL(&_mux);
    s.initialized = _initialized;
    s.advertising = _advertising;
    s.connected   = _connected;
    s.rxBytes     = _rxBytes;
    s.txBytes     = _txBytes;
    s.connects    = _connects;
    s.disconnects = _disconnects;
    memcpy(s.name, _name, sizeof(s.name));
    memcpy(s.addr, _addr, sizeof(s.addr));
    memcpy(s.peer, _peer, sizeof(s.peer));
    memcpy(s.last, _last, sizeof(s.last));
    portEXIT_CRITICAL(&_mux);
    return s;
}
