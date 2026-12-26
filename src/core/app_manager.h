#pragma once
#include <lvgl.h>
#include "app.h"

class AppManager {
public:
    static AppManager& instance();

    void set_launcher(lv_obj_t* launcher_screen);
    bool add_app(App* app);

    int  count() const { return _count; }
    App* at(int i) const { return (i >= 0 && i < _count) ? _apps[i] : nullptr; }

    lv_obj_t* launcher_screen() const { return _launcher; }

    void open_app(int index);              // 切换到第 index 个 app
    void go_home(bool animate = true);     // 回到桌面

private:
    AppManager() = default;

    static constexpr int MAX_APPS = 8;
    App* _apps[MAX_APPS] = {};
    int  _count = 0;

    lv_obj_t* _launcher      = nullptr;
    lv_obj_t* _current       = nullptr;
    int       _current_index = -1;          // -1 表示当前在桌面

    static void _gesture_cb(lv_event_t* e);
};