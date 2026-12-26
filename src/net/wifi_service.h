#pragma once
#include <Arduino.h>
#include <WiFi.h>

struct WifiNetwork {
    String ssid;
    int    rssi;
    bool   encrypted;
};

// Single owner of the WiFi state, shared by the WiFi app and the browser app.
// The ESP32 radio can only have one STA connection, so both apps must use this
// service instead of calling WiFi.begin() themselves.
class WifiService {
public:
    static WifiService& instance();

    void begin();                         // idempotent: STA mode, load NVS, auto-connect
    bool began() const { return _begun; }

    void set_enabled(bool on);            // off: disconnect + radio off
    bool enabled() const { return _enabled; }

    bool start_scan();                    // false = the driver refused to start
    int  poll_scan();                     // -2 failed, -1 running, >=0 count
    int  count() const { return _count; }
    const WifiNetwork* networks() const { return _nets; }

    bool connect(const String& ssid, const String& pwd, bool save = true);
    void disconnect(bool erase = false);
    void forget();

    bool   connected() const;
    bool   connecting() const { return _wantConnect; }
    int    status() const;
    String ip() const;
    String ssid() const;
    int    rssi() const;
    String saved_ssid() const { return _savedSsid; }

    void tick();                          // call periodically (auto retry/save)

private:
    WifiService() = default;

    bool     _begun          = false;
    bool     _eventsHooked   = false;
    bool     _enabled        = false;
    bool     _scanning       = false;
    int      _count          = 0;
    WifiNetwork _nets[30];

    bool     _wantConnect    = false;
    bool     _saveOnConnect  = false;
    uint32_t _connectStart   = 0;
    uint8_t  _connectTries   = 0;
    String   _pendingSsid;
    String   _pendingPwd;
    String   _savedSsid;
    String   _savedPwd;

    void _load();
    void _save(const String& ssid, const String& pwd);
};
