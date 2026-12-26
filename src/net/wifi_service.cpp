#include "wifi_service.h"
#include <Preferences.h>

static constexpr const char* NVS_NS  = "wifi";
static constexpr const char* NVS_SSID = "ssid";
static constexpr const char* NVS_PASS = "pass";

static const char* wifiStatusName(int s)
{
    switch (s) {
        case WL_IDLE_STATUS:      return "WL_IDLE_STATUS";
        case WL_NO_SSID_AVAIL:    return "WL_NO_SSID_AVAIL";
        case WL_SCAN_COMPLETED:   return "WL_SCAN_COMPLETED";
        case WL_CONNECTED:        return "WL_CONNECTED";
        case WL_CONNECT_FAILED:   return "WL_CONNECT_FAILED";
        case WL_CONNECTION_LOST:  return "WL_CONNECTION_LOST";
        case WL_DISCONNECTED:     return "WL_DISCONNECTED";
        default:                  return "WL_UNKNOWN";
    }
}

WifiService& WifiService::instance()
{
    static WifiService svc;
    return svc;
}

void WifiService::_load()
{
    Preferences prefs;
    // Open read-write so the first run does not log "nvs_open failed: NOT_FOUND".
    if (!prefs.begin(NVS_NS, false)) return;
    _savedSsid = prefs.getString(NVS_SSID, "");
    _savedPwd  = prefs.getString(NVS_PASS, "");
    prefs.end();
}

void WifiService::_save(const String& ssid, const String& pwd)
{
    Preferences prefs;
    if (!prefs.begin(NVS_NS, false)) return;
    prefs.putString(NVS_SSID, ssid);
    prefs.putString(NVS_PASS, pwd);
    prefs.end();
    _savedSsid = ssid;
    _savedPwd  = pwd;
}

void WifiService::begin()
{
    if (_begun) return;

    // IMPORTANT: register the WiFi event callback BEFORE WiFi.mode()/WiFi.begin().
    // Arduino-ESP32 2.0.17 has a known race: WiFiGeneric's event task walks/copies
    // _cbEventList while WiFi.onEvent() adds to it. Registering after WiFi.mode()
    // can crash with InstrFetchProhibited in WiFiEventCbList's copy constructor
    // (backtrace: WiFiEventCbList::WiFiEventCbList -> _eventCallback -> _arduino_event_task).
    if (!_eventsHooked) {
        _eventsHooked = true;
        WiFi.onEvent([](WiFiEvent_t event, WiFiEventInfo_t info) {
            switch (event) {
                case ARDUINO_EVENT_WIFI_STA_START:
                    Serial.println("[wifi-event] STA_START");
                    break;
                case ARDUINO_EVENT_WIFI_STA_CONNECTED:
                    Serial.println("[wifi-event] STA_CONNECTED");
                    break;
                case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
                    Serial.printf("[wifi-event] STA_DISCONNECTED reason=%u\n",
                                  (unsigned)info.wifi_sta_disconnected.reason);
                    break;
                case ARDUINO_EVENT_WIFI_STA_GOT_IP:
                    Serial.printf("[wifi-event] GOT_IP %s\n",
                                  WiFi.localIP().toString().c_str());
                    break;
                default:
                    break;
            }
        });
    }

    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
    // The service owns the retry logic. Leaving the driver's own auto-reconnect
    // on made it keep retrying forever after a wrong password / weak signal,
    // spamming STA_DISCONNECTED reason=15 and keeping the radio busy.
    WiFi.setAutoReconnect(false);
    // Keep WiFi modem sleep ENABLED. ESP-IDF aborts with
    // "Should enable WiFi modem sleep when both WiFi and Bluetooth are enabled"
    // (and later in coex_enable/esp_bt_controller_enable) if WiFi sleep is
    // disabled while BLE is active. The WiFi app and the BT app can both run.
    WiFi.setSleep(true);

    _begun   = true;
    _enabled = true;

    _load();
    Serial.printf("[wifi] begin: saved ssid=\"%s\"\n", _savedSsid.c_str());
    if (!_savedSsid.isEmpty()) {
        // Auto-connect with the credentials stored on the last successful join.
        connect(_savedSsid, _savedPwd, false);
    }
}

void WifiService::set_enabled(bool on)
{
    if (on) {
        begin();
        return;
    }
    Serial.println("[wifi] disable radio");
    _wantConnect = false;
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    _enabled = false;
    _begun   = false;
    _scanning = false;
}

bool WifiService::start_scan()
{
    begin();
    Serial.printf("[wifi] scan start (wantConnect=%d status=%d)\n", (int)_wantConnect, status());

    // A pending connection attempt owns the radio: the ESP32 driver answers a
    // scan request with WIFI_SCAN_FAILED while it is associating. Drop that
    // attempt first, otherwise the UI immediately shows "扫描失败".
    if (_wantConnect) {
        Serial.println("[wifi] scan: cancelling pending connect");
        _wantConnect = false;
        WiFi.setAutoReconnect(false);
        WiFi.disconnect(false, false);
        delay(30);
    }

    // Reuse a scan that is already running instead of starting a second one.
    if (WiFi.scanComplete() == WIFI_SCAN_RUNNING) {
        Serial.println("[wifi] scan already running");
        _scanning = true;
        return true;
    }

    WiFi.scanDelete();
    _scanning = true;

    // Right after the STA is enabled the driver can briefly refuse a scan with
    // WIFI_SCAN_FAILED; give it a few short retries before reporting failure.
    int16_t r = WIFI_SCAN_FAILED;
    for (int i = 1; i <= 3; i++) {
        r = WiFi.scanNetworks(true);   // async
        Serial.printf("[wifi] scanNetworks() try %d ret=%d\n", i, (int)r);
        if (r != WIFI_SCAN_FAILED) break;
        delay(200);
        WiFi.scanDelete();
    }
    if (r == WIFI_SCAN_FAILED) {
        _scanning = false;
        return false;
    }
    return true;
}

int WifiService::poll_scan()
{
    if (!_scanning) return _count;

    int16_t n = WiFi.scanComplete();
    if (n == WIFI_SCAN_RUNNING) return -1;
    if (n == WIFI_SCAN_FAILED) {
        _scanning = false;
        return -2;
    }

    _count = 0;
    for (int i = 0; i < n && _count < 30; i++) {
        String ssid = WiFi.SSID(i);
        if (ssid.isEmpty()) continue;
        _nets[_count].ssid      = ssid;
        _nets[_count].rssi      = WiFi.RSSI(i);
        _nets[_count].encrypted = (WiFi.encryptionType(i) != WIFI_AUTH_OPEN);
        _count++;
    }
    WiFi.scanDelete();
    _scanning = false;
    return _count;
}

bool WifiService::connect(const String& ssid, const String& pwd, bool save)
{
    begin();
    _pendingSsid = ssid;
    _pendingPwd  = pwd;
    _saveOnConnect = save;
    _wantConnect = true;
    _connectStart = millis();
    _connectTries = 1;

    Serial.printf("[wifi] connect ssid=\"%s\" pwd=\"%s\" (len=%u) save=%d\n",
                  ssid.c_str(), pwd.c_str(), (unsigned)pwd.length(), (int)save);

    WiFi.setAutoReconnect(false);
    WiFi.disconnect(false, false);
    delay(30);
    wl_status_t r = WiFi.begin(ssid.c_str(), pwd.c_str());
    Serial.printf("[wifi] begin() ret=%d (%s)\n", (int)r, wifiStatusName((int)r));
    return true;
}

void WifiService::disconnect(bool erase)
{
    _wantConnect = false;
    WiFi.disconnect(true, erase);
    if (erase) {
        _savedSsid = "";
        _savedPwd  = "";
    }
}

void WifiService::forget()
{
    _save("", "");
    disconnect(true);
}

bool WifiService::connected() const
{
    return WiFi.status() == WL_CONNECTED;
}

int WifiService::status() const
{
    return (int)WiFi.status();
}

String WifiService::ip() const
{
    return WiFi.localIP().toString();
}

String WifiService::ssid() const
{
    return WiFi.SSID();
}

int WifiService::rssi() const
{
    return WiFi.RSSI();
}

void WifiService::tick()
{
    if (!_wantConnect) return;

    if (WiFi.status() == WL_CONNECTED) {
        Serial.printf("[wifi] connected ip=%s rssi=%d\n",
                      WiFi.localIP().toString().c_str(), WiFi.RSSI());
        if (_saveOnConnect) {
            _save(_pendingSsid, _pendingPwd);
            Serial.printf("[wifi] saved ssid=\"%s\"\n", _pendingSsid.c_str());
        }
        _wantConnect = false;
        return;
    }

    if (millis() - _connectStart > 15000) {
        int st = (int)WiFi.status();
        if (_connectTries < 3) {
            _connectTries++;
            _connectStart = millis();
            Serial.printf("[wifi] retry %u/3, status=%d (%s), rssi=%d\n",
                          (unsigned)_connectTries, st, wifiStatusName(st), WiFi.RSSI());
            WiFi.disconnect(false, false);
            delay(30);
            wl_status_t r = WiFi.begin(_pendingSsid.c_str(), _pendingPwd.c_str());
            Serial.printf("[wifi] retry begin() ret=%d (%s)\n", (int)r, wifiStatusName((int)r));
        } else {
            Serial.printf("[wifi] GIVE UP after %u attempts, status=%d (%s)\n",
                          (unsigned)_connectTries, st, wifiStatusName(st));
            WiFi.printDiag(Serial);
            // Stop the driver from retrying forever in the background.
            WiFi.setAutoReconnect(false);
            WiFi.disconnect(false, false);
            Serial.println("[wifi] auto-reconnect disabled, radio idle");
            _wantConnect = false;
        }
    }
}
