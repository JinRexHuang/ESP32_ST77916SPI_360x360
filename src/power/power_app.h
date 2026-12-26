#pragma once
#include "../core/app.h"

// 桌面“关机”应用：点击后显示“正在关机...”，由 loop() 执行真正的关机流程。
class PowerOffApp : public App {
public:
    const char* name() const override { return "关机"; }
    const char* icon() const override { return LV_SYMBOL_POWER; }

    lv_obj_t* ensure_screen() override;
    void on_enter() override;

private:
    lv_obj_t* _screen = nullptr;
};
