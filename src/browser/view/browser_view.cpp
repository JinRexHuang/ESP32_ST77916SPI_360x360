#include "browser_view.h"
#include <lvgl.h>
#include <cstring>

static lv_obj_t* make_button(lv_obj_t* parent, const char* txt, int x, int w)
{
    lv_obj_t* b = lv_btn_create(parent);
    lv_obj_set_size(b, w, 34);
    lv_obj_align(b, LV_ALIGN_TOP_LEFT, x, 108);
    lv_obj_set_style_bg_color(b, lv_color_hex(0x2E86DE), 0);
    lv_obj_set_style_radius(b, 17, 0);
    lv_obj_t* l = lv_label_create(b);
    lv_label_set_text(l, txt);
    lv_obj_center(l);
    return b;
}

void BrowserView::create(lv_obj_t* parent)
{
    lv_obj_clean(parent);
    lv_obj_set_style_bg_color(parent, lv_color_hex(0x0A0A0A), 0);
    lv_obj_set_style_bg_opa(parent, LV_OPA_COVER, 0);

    lv_obj_t* title = lv_label_create(parent);
    lv_label_set_text(title, "浏览器 / 网络测试");
    lv_obj_set_style_text_color(title, lv_color_white(), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 12);

    lv_obj_t* wifi = lv_label_create(parent);
    lv_label_set_text(wifi, "WiFi: -");
    lv_obj_set_style_text_color(wifi, lv_color_hex(0x909090), 0);
    lv_obj_align(wifi, LV_ALIGN_TOP_MID, 0, 40);
    _wifi = wifi;

    lv_obj_t* url = lv_textarea_create(parent);
    lv_obj_set_size(url, 250, 36);
    lv_obj_align(url, LV_ALIGN_TOP_LEFT, 12, 64);
    lv_textarea_set_one_line(url, true);
    lv_textarea_set_text(url, "http://example.com/");
    lv_obj_set_style_text_font(url, &lv_font_montserrat_14, 0);
    _url = url;

    lv_obj_t* edit = lv_btn_create(parent);
    lv_obj_set_size(edit, 72, 36);
    lv_obj_align(edit, LV_ALIGN_TOP_LEFT, 272, 64);
    lv_obj_set_style_bg_color(edit, lv_color_hex(0x555555), 0);
    lv_obj_set_style_radius(edit, 10, 0);
    lv_obj_t* el = lv_label_create(edit);
    lv_label_set_text(el, "键盘");
    lv_obj_center(el);

    lv_obj_add_event_cb(edit, [](lv_event_t* e) {
        auto* self = static_cast<BrowserView*>(lv_event_get_user_data(e));
        bool hidden = lv_obj_has_flag((lv_obj_t*)self->_kb, LV_OBJ_FLAG_HIDDEN);
        self->_show_keyboard(hidden);
    }, LV_EVENT_CLICKED, this);

    lv_obj_t* b_test = make_button(parent, "访问", 12, 74);
    lv_obj_t* b_baidu = make_button(parent, "百度", 94, 64);
    lv_obj_t* b_ex = make_button(parent, "Example", 166, 82);
    lv_obj_t* b_204 = make_button(parent, "204", 256, 60);

    lv_obj_add_event_cb(b_test, [](lv_event_t* e) {
        auto* self = static_cast<BrowserView*>(lv_event_get_user_data(e));
        self->_show_keyboard(false);
        if (self->_test_cb) self->_test_cb();
    }, LV_EVENT_CLICKED, this);

    lv_obj_add_event_cb(b_baidu, [](lv_event_t* e) {
        auto* self = static_cast<BrowserView*>(lv_event_get_user_data(e));
        self->set_url("http://www.baidu.com/");
        self->_show_keyboard(false);
        if (self->_test_cb) self->_test_cb();
    }, LV_EVENT_CLICKED, this);

    lv_obj_add_event_cb(b_ex, [](lv_event_t* e) {
        auto* self = static_cast<BrowserView*>(lv_event_get_user_data(e));
        self->set_url("http://example.com/");
        self->_show_keyboard(false);
        if (self->_test_cb) self->_test_cb();
    }, LV_EVENT_CLICKED, this);

    lv_obj_add_event_cb(b_204, [](lv_event_t* e) {
        auto* self = static_cast<BrowserView*>(lv_event_get_user_data(e));
        self->set_url("http://connectivitycheck.gstatic.com/generate_204");
        self->_show_keyboard(false);
        if (self->_test_cb) self->_test_cb();
    }, LV_EVENT_CLICKED, this);

    lv_obj_t* box = lv_obj_create(parent);
    lv_obj_set_size(box, 336, 186);
    lv_obj_align(box, LV_ALIGN_TOP_MID, 0, 154);
    lv_obj_set_style_bg_color(box, lv_color_hex(0x151515), 0);
    lv_obj_set_style_border_color(box, lv_color_hex(0x2E86DE), 0);
    lv_obj_set_style_border_width(box, 1, 0);
    lv_obj_set_style_radius(box, 10, 0);
    lv_obj_set_style_pad_all(box, 8, 0);
    _result = box;

    lv_obj_t* lbl = lv_label_create(box);
    lv_label_set_text(lbl, "点“访问”测试外网。\n\n需要先到 WiFi 应用连上网络。");
    lv_obj_set_style_text_color(lbl, lv_color_hex(0xD0D0D0), 0);
    lv_obj_set_width(lbl, 312);
    lv_label_set_long_mode(lbl, LV_LABEL_LONG_WRAP);
    _label = lbl;

    lv_obj_t* done = lv_btn_create(parent);
    lv_obj_set_size(done, 80, 34);
    lv_obj_align(done, LV_ALIGN_TOP_RIGHT, -12, 154);
    lv_obj_set_style_bg_color(done, lv_color_hex(0x2ECC71), 0);
    lv_obj_set_style_radius(done, 17, 0);
    lv_obj_t* dl = lv_label_create(done);
    lv_label_set_text(dl, "完成");
    lv_obj_center(dl);
    lv_obj_add_flag(done, LV_OBJ_FLAG_HIDDEN);
    _done = done;

    lv_obj_add_event_cb(done, [](lv_event_t* e) {
        auto* self = static_cast<BrowserView*>(lv_event_get_user_data(e));
        self->_show_keyboard(false);
    }, LV_EVENT_CLICKED, this);

    lv_obj_t* kb = lv_keyboard_create(parent);
    lv_obj_set_size(kb, 340, 150);
    lv_obj_align(kb, LV_ALIGN_BOTTOM_MID, 0, -4);
    lv_keyboard_set_textarea(kb, url);
    lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
    _kb = kb;

    lv_obj_add_event_cb(kb, [](lv_event_t* e) {
        auto* self = static_cast<BrowserView*>(lv_event_get_user_data(e));
        lv_event_code_t code = lv_event_get_code(e);
        if (code == LV_EVENT_READY || code == LV_EVENT_CANCEL) {
            self->_show_keyboard(false);
        }
    }, LV_EVENT_ALL, this);
}

void BrowserView::_show_keyboard(bool show)
{
    if (!_kb) return;
    if (show) {
        lv_obj_clear_flag((lv_obj_t*)_kb, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag((lv_obj_t*)_result, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag((lv_obj_t*)_done, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag((lv_obj_t*)_kb, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag((lv_obj_t*)_result, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag((lv_obj_t*)_done, LV_OBJ_FLAG_HIDDEN);
    }
}

String BrowserView::url() const
{
    if (!_url) return String("http://example.com/");
    return String(lv_textarea_get_text((lv_obj_t*)_url));
}

void BrowserView::set_url(const char* u)
{
    if (_url) lv_textarea_set_text((lv_obj_t*)_url, u);
}

void BrowserView::set_wifi_status(const char* txt)
{
    if (_wifi) lv_label_set_text((lv_obj_t*)_wifi, txt);
}

void BrowserView::set_result(const char* txt)
{
    if (_label) lv_label_set_text((lv_obj_t*)_label, txt);
}
