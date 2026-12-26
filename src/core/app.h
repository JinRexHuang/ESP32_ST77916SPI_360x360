#pragma once
#include <lvgl.h>

// 所有"应用"都要实现这个接口
class App {
public:
    virtual ~App() = default;

    virtual const char* name() const = 0;    // 桌面上显示的名字
    virtual const char* icon() const = 0;    // 用 LV_SYMBOL_xxx 作为图标

    // 首次进入时创建 screen；再次进入返回同一个 screen（不要每次新建）
    virtual lv_obj_t* ensure_screen() = 0;

    virtual void on_enter() {}               // 从桌面进入时调用
    virtual void on_exit()  {}               // 返回桌面时调用
};