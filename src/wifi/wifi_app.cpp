#include "wifi_app.h"

lv_obj_t* WifiApp::ensure_screen() {
    if (!_built) {
        _screen = lv_obj_create(nullptr);  // 无 parent = 独立 screen
        _view.create(_screen);             // UI 画在这个 screen 上
        _presenter.begin(&_view);          // 只调一次：注册事件 + 启动轮询
        _built = true;
    }
    return _screen;
}

void WifiApp::on_enter() {
    // 想进入时自动扫描，可在这里调 _presenter 的公开方法
}

void WifiApp::on_exit() {
    // 退出时把密码弹窗收掉，否则下次进来 _popup 还在，点加密网络会没反应。
    _view.hide_password_popup();
}