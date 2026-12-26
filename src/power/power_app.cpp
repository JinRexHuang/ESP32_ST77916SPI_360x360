#include "power_app.h"
#include "power_manager.h"

lv_obj_t* PowerOffApp::ensure_screen() {
    if (_screen) return _screen;

    _screen = lv_obj_create(nullptr);
    lv_obj_set_style_bg_color(_screen, lv_color_black(), 0);

    lv_obj_t* label = lv_label_create(_screen);
    lv_label_set_text(label, "正在关机...");
    lv_obj_set_style_text_color(label, lv_color_white(), 0);
    lv_obj_center(label);

    lv_obj_t* hint = lv_label_create(_screen);
    lv_label_set_text(hint, "按 RST 键重新开机");
    lv_obj_set_style_text_color(hint, lv_color_hex(0x888888), 0);
    lv_obj_align(hint, LV_ALIGN_BOTTOM_MID, 0, -24);

    return _screen;
}

void PowerOffApp::on_enter() {
    // 不在 LVGL 事件回调里直接进入 deep sleep；只置位，loop() 下一轮处理。
    PowerManager::requestShutdown();
}
