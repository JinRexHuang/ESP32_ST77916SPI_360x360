#pragma once
#include <Arduino.h>
#include "../../net/wifi_service.h"

// Thin MVP model wrapper around the shared WifiService. The service owns the
// radio and NVS credentials; both the WiFi app and the browser app use it.
class WifiModel {
public:
    void begin() { WifiService::instance().begin(); }

    bool start_scan() { return WifiService::instance().start_scan(); }
    int  poll_scan()  { return WifiService::instance().poll_scan(); }
    const WifiNetwork* get_networks() const { return WifiService::instance().networks(); }
    int  get_network_count() const { return WifiService::instance().count(); }

    void set_enabled(bool on) { WifiService::instance().set_enabled(on); }

    void connect_to_wifi(const String& ssid, const String& password) {
        WifiService::instance().connect(ssid, password, true);
    }
    int    get_wifi_status() { return WifiService::instance().status(); }
    bool   is_connecting()   { return WifiService::instance().connecting(); }
    String get_ip_address()  { return WifiService::instance().ip(); }
    String get_saved_ssid()  { return WifiService::instance().saved_ssid(); }
    String get_ssid()        { return WifiService::instance().ssid(); }
    int    get_rssi()        { return WifiService::instance().rssi(); }
    bool   is_connected()    { return WifiService::instance().connected(); }
    void   disconnect_wifi() { WifiService::instance().disconnect(false); }
};
