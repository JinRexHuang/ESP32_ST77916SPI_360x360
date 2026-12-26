#include "bt_presenter.h"
#include <lvgl.h>
#include <cstdio>

static BtPresenter* g_bt = nullptr;

void BtPresenter::begin(BtView* view)
{
    if (_begun) return;
    _begun = true;
    _view = view;
    g_bt = this;

    _view->on_start_clicked([this]() { _on_start(); });
    _view->on_disconnect_clicked([this]() { _on_disconnect(); });

    _model.begin();

    lv_timer_create([](lv_timer_t*) {
        if (g_bt) g_bt->tick();
    }, 200, nullptr);
}

void BtPresenter::on_enter()
{
    _model.begin();
    if (!_model.snapshot().connected) {
        _model.startAdvertising();
    }
}

void BtPresenter::_on_start()
{
    _model.begin();
    _model.startAdvertising();
}

void BtPresenter::_on_disconnect()
{
    _model.disconnectPeer();
}

void BtPresenter::tick()
{
    if (!_view) return;

    BtSnapshot s = _model.snapshot();
    if (!s.initialized) {
        _view->set_status("初始化失败", 0xE74C3C);
        return;
    }

    // Restart advertising outside the BLE callback, once the old link is gone.
    if (!s.connected && !s.advertising) {
        _model.startAdvertising();
    }

    if (s.connected) {
        _view->set_status("已连接", 0x2ECC71);
        char p[32];
        snprintf(p, sizeof(p), "对端: %s", s.peer[0] ? s.peer : "?");
        _view->set_peer(p);
    } else if (s.advertising) {
        _view->set_status("广播中，等待手机连接", 0xF39C12);
        _view->set_peer("对端: -");
    } else {
        _view->set_status("已停止", 0x909090);
        _view->set_peer("对端: -");
    }

    char info[64];
    snprintf(info, sizeof(info), "%s  %s", s.name, s.addr);
    _view->set_info(info);

    _view->set_counter(s.rxBytes, s.txBytes, s.connects);
    _view->set_last(s.last[0] ? s.last : "-");
}
