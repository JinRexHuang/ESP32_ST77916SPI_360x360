#include "browser_presenter.h"
#include <lvgl.h>
#include <WiFi.h>
#include <cstdio>
#include <cstring>
#include "../../net/wifi_service.h"

static BrowserPresenter* g_browser = nullptr;

void BrowserPresenter::begin(BrowserView* view)
{
    if (_begun) return;
    _begun = true;
    _view = view;
    g_browser = this;

    WifiService::instance().begin();
    _model.begin();

    _view->on_test([this]() { _on_test(); });

    lv_timer_create([](lv_timer_t*) {
        if (g_browser) g_browser->tick();
    }, 200, nullptr);
}

void BrowserPresenter::on_enter()
{
    WifiService::instance().begin();
}

void BrowserPresenter::_on_test()
{
    if (!_view) return;

    if (WiFi.status() != WL_CONNECTED) {
        _view->set_result("WiFi 未连接。\n\n请先回到桌面，打开 WiFi 应用，\n连接一个能上网的热点。");
        return;
    }

    String u = _view->url();
    if (u.isEmpty()) {
        _view->set_result("URL 为空");
        return;
    }

    if (!_model.request(u)) {
        _view->set_result("上一个请求还在进行，请稍等...");
        return;
    }
    _view->set_result("正在请求...\n最长等待 8 秒");
}

void BrowserPresenter::tick()
{
    if (!_view) return;

    uint32_t now = millis();
    if (now - _lastWifiMs > 500) {
        _lastWifiMs = now;
        char w[96];
        if (WiFi.status() == WL_CONNECTED) {
            snprintf(w, sizeof(w), "WiFi: %s  %s  %d dBm",
                     WiFi.SSID().c_str(), WiFi.localIP().toString().c_str(), WiFi.RSSI());
        } else {
            snprintf(w, sizeof(w), "WiFi: 未连接");
        }
        _view->set_wifi_status(w);
    }

    BrowserResult r;
    if (!_model.poll(r)) return;

    char out[700];
    if (r.code > 0) {
        snprintf(out, sizeof(out),
                 "HTTP %d  %s\n%d 字节 / %lu ms\n\n%.480s",
                 r.code, r.ok ? "OK" : "非 2xx",
                 r.bytes, (unsigned long)r.ms, r.body);
    } else {
        snprintf(out, sizeof(out),
                 "请求失败\n%s\n耗时 %lu ms\n\n检查：WiFi 是否能上网 / URL 是否 http",
                 r.error[0] ? r.error : "未知错误",
                 (unsigned long)r.ms);
    }
    _view->set_result(out);
}
