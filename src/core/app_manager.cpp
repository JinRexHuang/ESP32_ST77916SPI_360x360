#include "app_manager.h"
#include <Arduino.h>

AppManager& AppManager::instance() {
    static AppManager mgr;
    return mgr;
}

void AppManager::set_launcher(lv_obj_t* s) { _launcher = s; }

bool AppManager::add_app(App* app) {
    if (!app || _count >= MAX_APPS) return false;
    _apps[_count++] = app;
    return true;
}

void AppManager::open_app(int index) {
    if (index < 0 || index >= _count) return;

    App* app = _apps[index];
    Serial.printf("[app] open index=%d name=%s\n", index, app->name());
    lv_obj_t* scr = app->ensure_screen();
    if (!scr) return;

    // 同一个 screen 只挂一次手势：先移除再添加，避免重复
    lv_obj_remove_event_cb(scr, _gesture_cb);
    lv_obj_add_event_cb(scr, _gesture_cb, LV_EVENT_GESTURE, nullptr);

    // 通知上一个 app 退出
    if (_current_index >= 0 && _current_index < _count) {
        _apps[_current_index]->on_exit();
    }

    _current       = scr;
    _current_index = index;

    // auto_del=false：保留旧 screen，下次可以秒回
    // lv_scr_load_anim(scr, LV_SCR_LOAD_ANIM_FADE_ON, 200, 0, false);
    lv_scr_load(scr);

    app->on_enter();
}

void AppManager::go_home(bool animate) {
    if (!_launcher) return;

    if (_current_index >= 0 && _current_index < _count) {
        _apps[_current_index]->on_exit();
    }
    _current_index = -1;

    lv_scr_load(_launcher); // 直接切；不要在这里 lv_refr_now()，
                            // 在事件/定时器回调里强制整屏刷新会重入渲染并卡住
    // if (animate) {
    //     lv_scr_load_anim(_launcher, LV_SCR_LOAD_ANIM_FADE_ON, 200, 0, false);
    // } else {
    //     lv_scr_load(_launcher);
    // }
    _current = _launcher;
}

void AppManager::_gesture_cb(lv_event_t* e) {
    lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_get_act());
    if (dir == LV_DIR_RIGHT) {
        AppManager::instance().go_home(true);
    }
}
