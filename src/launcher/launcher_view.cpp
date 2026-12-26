#include "launcher_view.h"
#include "../core/app_manager.h"
#include <Arduino.h>

extern volatile bool g_suppressClick;

LV_IMG_DECLARE(launcher);

void LauncherView::create(lv_obj_t* screen) {
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x0A0A0A), 0);

    // 方法一：使用样式设置背景图 (推荐，不影响布局)
    // lv_obj_set_style_bg_img_src(screen, "S:/launcher.bin", 0);
    lv_obj_set_style_bg_img_src(screen, &launcher, 0);

    lv_obj_t* title = lv_label_create(screen);
    lv_label_set_text(title, "应用");
    lv_obj_set_style_text_color(title, lv_color_white(), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 34);
    _title = title;

    // 后台音乐播放时，桌面顶部居中显示一个音乐图标徽章（替代“应用”标题）。
    _bgBadge = lv_obj_create(screen);
    lv_obj_set_size(_bgBadge, 46, 46);
    lv_obj_align(_bgBadge, LV_ALIGN_TOP_MID, 0, 8);
    lv_obj_set_style_radius(_bgBadge, 23, 0);
    lv_obj_set_style_bg_color(_bgBadge, lv_color_hex(0x1E90FF), 0);
    lv_obj_set_style_bg_opa(_bgBadge, 235, 0);
    lv_obj_set_style_border_color(_bgBadge, lv_color_white(), 0);
    lv_obj_set_style_border_width(_bgBadge, 2, 0);
    lv_obj_set_style_shadow_color(_bgBadge, lv_color_black(), 0);
    lv_obj_set_style_shadow_opa(_bgBadge, 80, 0);
    lv_obj_set_style_shadow_width(_bgBadge, 8, 0);
    lv_obj_set_style_shadow_ofs_y(_bgBadge, 3, 0);
    lv_obj_set_style_pad_all(_bgBadge, 0, 0);
    lv_obj_clear_flag(_bgBadge, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t* badgeIcon = lv_label_create(_bgBadge);
    lv_label_set_text(badgeIcon, LV_SYMBOL_AUDIO);
    lv_obj_set_style_text_color(badgeIcon, lv_color_white(), 0);
    lv_obj_center(badgeIcon);
    lv_obj_add_flag(_bgBadge, LV_OBJ_FLAG_HIDDEN);

    _grid = lv_obj_create(screen);
    // 7 个应用排成 3 行；高度从 240 增至 280，避免第三行被裁掉。
    lv_obj_set_size(_grid, 260, 280);
    lv_obj_align(_grid, LV_ALIGN_CENTER, 0, 25);
    lv_obj_set_style_bg_opa(_grid, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(_grid, 0, 0);
    lv_obj_set_style_pad_all(_grid, 0, 0);
    lv_obj_set_flex_flow(_grid, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_flex_align(_grid,
        LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_gap(_grid, 12, 0);
    lv_obj_clear_flag(_grid, LV_OBJ_FLAG_SCROLLABLE);
}

void LauncherView::set_music_playing(bool playing) {
    if (!_bgBadge || !_title) return;
    if (playing) {
        lv_obj_clear_flag(_bgBadge, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(_title, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(_bgBadge, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(_title, LV_OBJ_FLAG_HIDDEN);
    }
}

void LauncherView::rebuild() {
    if (!_grid) return;
    lv_obj_clean(_grid);

    AppManager& mgr = AppManager::instance();

    for (int i = 0; i < mgr.count(); i++) {
        App* app = mgr.at(i);

        lv_obj_t* tile = lv_btn_create(_grid);
        lv_obj_set_size(tile, 76, 76);
        lv_obj_set_style_radius(tile, 18, 0);

        // 1. 背景：半透明白色 (约 20% 不透明度)
        lv_obj_set_style_bg_color(tile, lv_color_white(), 0);
        lv_obj_set_style_bg_opa(tile, 50, 0); 

        // 2. 边框：半透明白色，模拟玻璃边缘反光
        lv_obj_set_style_border_color(tile, lv_color_white(), 0);
        lv_obj_set_style_border_opa(tile, 100, 0); 
        lv_obj_set_style_border_width(tile, 1, 0);

        // 3. 阴影：增加一点层次感
        lv_obj_set_style_shadow_color(tile, lv_color_black(), 0);
        lv_obj_set_style_shadow_opa(tile, 80, 0);
        lv_obj_set_style_shadow_width(tile, 10, 0);
        lv_obj_set_style_shadow_ofs_y(tile, 4, 0);

        lv_obj_t* icon = lv_label_create(tile);
        lv_label_set_text(icon, app->icon());
        lv_obj_set_style_text_color(icon, lv_color_white(), 0);
        lv_obj_align(icon, LV_ALIGN_CENTER, 0, -12);

        lv_obj_t* name = lv_label_create(tile);
        lv_label_set_text(name, app->name());
        lv_obj_set_style_text_color(name, lv_color_white(), 0);
        lv_obj_align(name, LV_ALIGN_BOTTOM_MID, 0, -8);

        // 用 user_data 把索引带进回调
        lv_obj_add_event_cb(tile, [](lv_event_t* e) {
            if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;
            int idx = (int)(intptr_t)lv_event_get_user_data(e);
            if (g_suppressClick) {
                g_suppressClick = false;
                Serial.println("[ui] tile click suppressed after swipe");
                return;
            }
            Serial.printf("[ui] launcher tile clicked idx=%d\n", idx);
            AppManager::instance().open_app(idx);
        }, LV_EVENT_CLICKED, (void*)(intptr_t)i);
    }
}
