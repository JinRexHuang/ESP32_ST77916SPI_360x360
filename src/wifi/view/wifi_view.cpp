#include "wifi_view.h"
#include <lvgl.h>
#include <cstdio>

void WifiView::create(lv_obj_t* parent) {
    // lv_obj_t* scr = lv_scr_act();
    lv_obj_clean(parent);
    lv_obj_set_style_bg_color(parent, lv_color_hex(0x0A0A0A), 0);
    lv_obj_set_style_bg_opa(parent, LV_OPA_COVER, 0);

    // ---- 标题（偏左，y=22）----
    lv_obj_t* title = lv_label_create(parent);
    lv_label_set_text(title, "WiFi 扫描");
    lv_obj_set_style_text_color(title, lv_color_white(), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, -35, 22);

    // ---- WiFi 开关（偏右，与标题同一水平线）----
    lv_obj_t* sw = lv_switch_create(parent);
    lv_obj_set_size(sw, 46, 24);
    lv_obj_align(sw, LV_ALIGN_TOP_MID, 50, 18);
    lv_obj_add_state(sw, LV_STATE_CHECKED);
    _switch = sw;

    // ---- 扫描按钮（居中，y=62）----
    lv_obj_t* btn = lv_btn_create(parent);
    lv_obj_set_size(btn, 130, 42);
    lv_obj_align(btn, LV_ALIGN_TOP_MID, 0, 62);
    lv_obj_set_style_bg_color(btn, lv_color_hex(0x2E86DE), 0);
    lv_obj_set_style_radius(btn, 21, 0);
    lv_obj_t* bl = lv_label_create(btn);
    lv_label_set_text(bl, LV_SYMBOL_REFRESH " 扫描");
    lv_obj_center(bl);

    // ---- 状态标签（y=115）----
    lv_obj_t* st = lv_label_create(parent);
    lv_label_set_text(st, "点击扫描开始搜索");
    lv_obj_set_style_text_color(st, lv_color_hex(0xA0A0A0), 0);
    lv_obj_set_width(st, 330);
    lv_label_set_long_mode(st, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_align(st, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(st, LV_ALIGN_TOP_MID, 0, 115);
    _status = st;

    // ---- 网络列表（250x160，y=140，圆形屏安全区）----
    lv_obj_t* lst = lv_list_create(parent);
    lv_obj_set_size(lst, 250, 160);
    lv_obj_align(lst, LV_ALIGN_TOP_MID, 0, 140);
    lv_obj_set_style_bg_color(lst, lv_color_hex(0x151515), 0);
    lv_obj_set_style_border_color(lst, lv_color_hex(0x2E86DE), 0);
    lv_obj_set_style_border_width(lst, 1, 0);
    lv_obj_set_style_radius(lst, 12, 0);
    lv_obj_set_style_pad_all(lst, 4, 0);
    _list = lst;

    // ---- 事件绑定：通过 user_data 把 this 传给 LVGL 回调 ----
    lv_obj_add_event_cb(btn, [](lv_event_t* e) {
        auto* self = static_cast<WifiView*>(lv_event_get_user_data(e));
        if (lv_event_get_code(e) == LV_EVENT_CLICKED && self->_scan_cb)
            self->_scan_cb();
    }, LV_EVENT_CLICKED, this);

    lv_obj_add_event_cb(sw, [](lv_event_t* e) {
        auto* self = static_cast<WifiView*>(lv_event_get_user_data(e));
        if (lv_event_get_code(e) == LV_EVENT_VALUE_CHANGED && self->_switch_cb)
            self->_switch_cb();
    }, LV_EVENT_VALUE_CHANGED, this);
}

void WifiView::on_scan_clicked(EventCb cb)   { _scan_cb = cb; }
void WifiView::on_switch_changed(EventCb cb) { _switch_cb = cb; }

bool WifiView::is_switch_on() const {
    return _switch && lv_obj_has_state((lv_obj_t*)_switch, LV_STATE_CHECKED);
}

void WifiView::set_status_text(const char* txt) {
    if (_status) lv_label_set_text((lv_obj_t*)_status, txt);
}

void WifiView::clear_list() {
    if (_list) lv_obj_clean((lv_obj_t*)_list);
}

void WifiView::add_network(const char* ssid, int rssi, bool enc) {
    if (!_list) return;
    char buf[80];
    std::snprintf(buf, sizeof(buf), "%s  %ddBm%s", ssid, rssi, enc ? " *" : "");
    lv_obj_t* btn = lv_list_add_btn((lv_obj_t*)_list, LV_SYMBOL_WIFI, buf);
    lv_obj_t* txt = lv_obj_get_child(btn, -1);
    if (txt) {
        lv_label_set_long_mode(txt, LV_LABEL_LONG_DOT);   // 超长截断显示 ...
        lv_obj_set_width(txt, 155);
    }
    // 把 ssid 和 enc 打包传给点击事件。
    // 注意：池子必须 >= WifiService 的扫描上限（现在 30），否则第 21 个网络
    // 会覆盖第 1 个网络的 SSID：界面显示的是 A，点击后连接的却是 B。
    static char ssid_bufs[32][33];
    static int idx = 0;
    strncpy(ssid_bufs[idx], ssid, 32);
    ssid_bufs[idx][32] = 0;
    lv_obj_set_user_data(btn, &ssid_bufs[idx]);
    idx = (idx + 1) % 32;

    lv_obj_add_event_cb(btn, [](lv_event_t* e) {
        auto* self = static_cast<WifiView*>(lv_event_get_user_data(e));
        lv_obj_t* target = lv_event_get_target(e);
        const char* clicked_ssid = (const char*)lv_obj_get_user_data(target);
        if (self->_item_cb && clicked_ssid) {
            // 这里简单判断有没有 * 号来识别是否加密
            bool is_enc = strstr(lv_label_get_text(lv_obj_get_child(target, -1)), "*") != nullptr;
            self->_item_cb(clicked_ssid, is_enc);
        }
    }, LV_EVENT_CLICKED, this);
}

// 显示密码弹窗
//
// 圆形屏的四个角在可视区外，键盘自身最下面一排的 123/ABC 键会被切掉，
// 所以这里把键盘放大到 320x180，并在键盘上方单独放 abc/123/#+ 三个模式键。
void WifiView::show_password_popup(const char* ssid) {
    strncpy(_selected_ssid, ssid, 32);
    if (_popup) return;

    _popup = lv_obj_create(lv_scr_act());
    lv_obj_set_size((lv_obj_t*)_popup, 360, 360);
    lv_obj_set_style_bg_color((lv_obj_t*)_popup, lv_color_black(), 0);
    lv_obj_set_style_bg_opa((lv_obj_t*)_popup, 180, 0);
    lv_obj_set_style_border_width((lv_obj_t*)_popup, 0, 0);

    // 标题（圆顶可用宽度仅 ~148，标题必须窄）
    lv_obj_t* title = lv_label_create((lv_obj_t*)_popup);
    lv_label_set_text_fmt(title, "连接到: %s", ssid);
    lv_obj_set_style_text_color(title, lv_color_white(), 0);
    lv_obj_set_width(title, 140);
    lv_label_set_long_mode(title, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);

    // 输入框
    _textarea = lv_textarea_create((lv_obj_t*)_popup);
    lv_obj_set_size((lv_obj_t*)_textarea, 200, 32);
    lv_obj_align((lv_obj_t*)_textarea, LV_ALIGN_TOP_MID, 0, 34);
    lv_textarea_set_password_mode((lv_obj_t*)_textarea, false);
    lv_textarea_set_placeholder_text((lv_obj_t*)_textarea, "输入密码");
    lv_textarea_set_one_line((lv_obj_t*)_textarea, true);
    lv_textarea_set_max_length((lv_obj_t*)_textarea, 63);

       // ---- 连接 / 取消：上移到 y=58（底部 86）----
    lv_obj_t* btn_ok = lv_btn_create((lv_obj_t*)_popup);
    lv_obj_set_size(btn_ok, 88, 28);
    lv_obj_align(btn_ok, LV_ALIGN_TOP_MID, -50, 78);   // 70 → 58
    lv_obj_set_style_bg_color(btn_ok, lv_color_hex(0x2E86DE), 0);
    lv_obj_t* lbl_ok = lv_label_create(btn_ok);
    lv_label_set_text(lbl_ok, "连接");
    lv_obj_center(lbl_ok);

    lv_obj_t* btn_cancel = lv_btn_create((lv_obj_t*)_popup);
    lv_obj_set_size(btn_cancel, 88, 28);
    lv_obj_align(btn_cancel, LV_ALIGN_TOP_MID, 50, 78); // 70 → 58
    lv_obj_set_style_bg_color(btn_cancel, lv_color_hex(0x555555), 0);
    lv_obj_t* lbl_cancel = lv_label_create(btn_cancel);
    lv_label_set_text(lbl_cancel, "取消");
    lv_obj_center(lbl_cancel);

    // ---- 键盘：下移到 offset -70（底边 y=290，仍在圆内）----
    _kb = lv_keyboard_create((lv_obj_t*)_popup);
    lv_obj_set_size((lv_obj_t*)_kb, 280, 170);
    lv_obj_align((lv_obj_t*)_kb, LV_ALIGN_BOTTOM_MID, 0, -30); // -80 → -70
    lv_keyboard_set_textarea((lv_obj_t*)_kb, (lv_obj_t*)_textarea);
    lv_keyboard_set_mode((lv_obj_t*)_kb, LV_KEYBOARD_MODE_TEXT_LOWER);

    // 事件
    lv_obj_add_event_cb(btn_ok, [](lv_event_t* e) {
        auto* self = static_cast<WifiView*>(lv_event_get_user_data(e));
        if (self->_connect_cb) {
            self->_connect_cb(self->_selected_ssid, lv_textarea_get_text((lv_obj_t*)self->_textarea));
        }
    }, LV_EVENT_CLICKED, this);

    lv_obj_add_event_cb(btn_cancel, [](lv_event_t* e) {
        auto* self = static_cast<WifiView*>(lv_event_get_user_data(e));
        self->hide_password_popup();
    }, LV_EVENT_CLICKED, this);
}

// 隐藏并销毁弹窗
void WifiView::hide_password_popup() {
    if (_popup) {
        lv_obj_del((lv_obj_t*)_popup);
        _popup = nullptr;
        _textarea = nullptr;
        _kb = nullptr;
    }
}