#pragma once
#include <lvgl.h>

class LauncherView {
public:
    void create(lv_obj_t* screen);   // 在 launcher screen 上建好网格容器
    void rebuild();                  // 按 AppManager 的注册表刷新图标
    void set_music_playing(bool playing); // 顶部居中后台音乐图标

private:
    lv_obj_t* _grid = nullptr;
    lv_obj_t* _title = nullptr;
    lv_obj_t* _bgBadge = nullptr;
};
