#include "wifi_presenter.h"
#include <lvgl.h>
#include <cstdio>
#include <cstring>
#include <WiFi.h>
#include "../../net/wifi_service.h"
#include "wifi_secrets.h"

static WifiPresenter* g_presenter = nullptr;

void WifiPresenter::begin(WifiView* view)
{
    if (_begun) return;
    _begun = true;
    _view = view;
    g_presenter = this;

    _view->on_scan_clicked([this]() { _on_scan_clicked(); });
    _view->on_switch_changed([this]() { _on_switch_changed(); });

    _model.begin();                 // STA mode + auto-connect saved credentials
    _view->on_item_clicked([this](const char* ssid, bool is_enc) {
        const char* pwd = is_enc ? WIFI_TEST_PASSWORD : "";
        Serial.printf("[wifi-presenter] item click ssid=\"%s\" enc=%d pwd_len=%u\n",
                      ssid, (int)is_enc, (unsigned)strlen(pwd));
        // Show the exact SSID that is being connected, so a wrong-row click is
        // immediately visible on the screen as well as in the log.
        char sbuf[80];
        snprintf(sbuf, sizeof(sbuf), "连接 %s ...", ssid);
        _view->set_status_text(sbuf);
        _model.connect_to_wifi(ssid, pwd);
        _connecting   = true;
        _connectStart = millis();
    });

    _view->on_connect_confirm([this](const char* ssid, const char* pwd) {
        _view->hide_password_popup();
        Serial.printf("[wifi-presenter] manual confirm ssid=\"%s\" pwd=\"%s\" (len=%u)\n",
                      ssid, pwd, (unsigned)strlen(pwd));
        _view->set_status_text("正在连接...");
        _model.connect_to_wifi(ssid, pwd);
        _connecting   = true;
        _connectStart = millis();
    });

    // 200 ms poll: connection state + async scan result
    lv_timer_create([](lv_timer_t*) {
        if (g_presenter) g_presenter->tick();
    }, 200, nullptr);

    if (_model.is_connected()) {
        char buf[64];
        snprintf(buf, sizeof(buf), "已连接: %s", _model.get_ip_address().c_str());
        _view->set_status_text(buf);
    } else if (!_model.get_saved_ssid().isEmpty()) {
        _view->set_status_text("正在连接已保存的网络...");
        _connecting   = true;
        _connectStart = millis();
    } else {
        _view->set_status_text("WiFi 已开启，点击扫描");
    }
}

void WifiPresenter::_on_scan_clicked()
{
    if (_scanning) return;
    if (!_view->is_switch_on()) {
        _view->set_status_text("请先打开 WiFi 开关");
        return;
    }
    _view->set_status_text("正在扫描...");
    _view->clear_list();
    _model.set_enabled(true);

    // Scanning cancels any pending connection attempt, so clear the UI state
    // too; otherwise the old timeout would overwrite the scan status later.
    _connecting = false;

    if (!_model.start_scan()) {
        _scanning = false;
        _view->set_status_text("扫描失败（射频忙，请稍后重试）");
        Serial.println("[wifi-presenter] scan start failed");
        return;
    }
    _scanning = true;
}

void WifiPresenter::_on_switch_changed()
{
    if (_view->is_switch_on()) {
        _model.set_enabled(true);
        _view->set_status_text("WiFi 已开启，点击扫描");
        if (!_model.get_saved_ssid().isEmpty() && !_model.is_connected()) {
            _connecting   = true;
            _connectStart = millis();
        }
    } else {
        _model.disconnect_wifi();
        _model.set_enabled(false);
        _view->clear_list();
        _view->set_status_text("WiFi 已关闭");
        _connecting = false;
        _scanning   = false;
    }
}

void WifiPresenter::tick()
{
    WifiService::instance().tick();

    // Connection state is polled every tick, even when no scan is running.
    if (_connecting) {
        int st = _model.get_wifi_status();
        if (st == WL_CONNECTED) {
            char buf[64];
            snprintf(buf, sizeof(buf), "已连接: %s", _model.get_ip_address().c_str());
            _view->set_status_text(buf);
            Serial.printf("[wifi-presenter] CONNECTED ip=%s\n", _model.get_ip_address().c_str());
            _connecting = false;
        } else if (!_model.is_connecting()) {
            // WifiService has finished its retries; show the final status code.
            char buf[80];
            snprintf(buf, sizeof(buf), "连接失败 (status=%d)", st);
            _view->set_status_text(buf);
            Serial.printf("[wifi-presenter] FAILED status=%d rssi=%d\n", st, _model.get_rssi());
            WiFi.printDiag(Serial);
            _connecting = false;
        } else {
            static uint32_t lastLog = 0;
            if (millis() - lastLog > 1000) {
                lastLog = millis();
                int rssi = _model.get_rssi();
                Serial.printf("[wifi-presenter] connecting... status=%d rssi=%d%s\n",
                              st, rssi, (rssi < -80) ? " (WEAK SIGNAL)" : "");
            }
        }
    }

    if (!_scanning) return;

    int n = _model.poll_scan();
    if (n == -1) return;               // still scanning

    _scanning = false;
    if (n == -2) { _view->set_status_text("扫描失败，请重试"); return; }
    if (n == 0)  { _view->set_status_text("未找到 (手机热点请开 2.4GHz)"); return; }

    char buf[32];
    snprintf(buf, sizeof(buf), "找到 %d 个网络", n);
    _view->set_status_text(buf);

    const WifiNetwork* nets = _model.get_networks();
    for (int i = 0; i < _model.get_network_count(); i++) {
        _view->add_network(nets[i].ssid.c_str(), nets[i].rssi, nets[i].encrypted);
    }
}
