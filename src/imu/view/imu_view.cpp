#include "imu_view.h"
#include <lvgl.h>
#include <cstdio>

void ImuView::create(lv_obj_t* parent)
{
    lv_obj_clean(parent);
    lv_obj_set_style_bg_color(parent, lv_color_hex(0x0A0A0A), 0);
    lv_obj_set_style_bg_opa(parent, LV_OPA_COVER, 0);

    lv_obj_t* title = lv_label_create(parent);
    lv_label_set_text(title, "陀螺仪 MPU9250");
    lv_obj_set_style_text_color(title, lv_color_white(), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 14);

    lv_obj_t* st = lv_label_create(parent);
    lv_label_set_text(st, "未检测到");
    lv_obj_set_style_text_color(st, lv_color_hex(0x909090), 0);
    lv_obj_align(st, LV_ALIGN_TOP_MID, 0, 42);
    _status = st;

    lv_obj_t* g = lv_label_create(parent);
    lv_label_set_text(g, "GX +000.0  GY +000.0  GZ +000.0 dps");
    lv_obj_set_style_text_color(g, lv_color_hex(0x2ECC71), 0);
    lv_obj_align(g, LV_ALIGN_TOP_MID, 0, 70);
    _gyro = g;

    lv_obj_t* a = lv_label_create(parent);
    lv_label_set_text(a, "AX +0.00  AY +0.00  AZ +0.00 g");
    lv_obj_set_style_text_color(a, lv_color_hex(0x3498DB), 0);
    lv_obj_align(a, LV_ALIGN_TOP_MID, 0, 98);
    _accel = a;

    lv_obj_t* t = lv_label_create(parent);
    lv_label_set_text(t, "温度 --.- C");
    lv_obj_set_style_text_color(t, lv_color_hex(0xC0C0C0), 0);
    lv_obj_align(t, LV_ALIGN_TOP_MID, 0, 126);
    _temp = t;

    lv_obj_t* bar = lv_bar_create(parent);
    lv_obj_set_size(bar, 300, 14);
    lv_obj_align(bar, LV_ALIGN_TOP_MID, 0, 152);
    lv_bar_set_range(bar, 0, 500);
    lv_bar_set_value(bar, 0, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(bar, lv_color_hex(0x333333), LV_PART_MAIN);
    lv_obj_set_style_bg_color(bar, lv_color_hex(0x2ECC71), LV_PART_INDICATOR);
    _bar = bar;

    lv_obj_t* b1 = lv_btn_create(parent);
    lv_obj_set_size(b1, 100, 38);
    lv_obj_align(b1, LV_ALIGN_TOP_MID, -62, 184);
    lv_obj_set_style_bg_color(b1, lv_color_hex(0x2E86DE), 0);
    lv_obj_set_style_radius(b1, 19, 0);
    lv_obj_t* l1 = lv_label_create(b1);
    lv_label_set_text(l1, "校准");
    lv_obj_center(l1);

    lv_obj_t* b2 = lv_btn_create(parent);
    lv_obj_set_size(b2, 100, 38);
    lv_obj_align(b2, LV_ALIGN_TOP_MID, 62, 184);
    lv_obj_set_style_bg_color(b2, lv_color_hex(0x555555), 0);
    lv_obj_set_style_radius(b2, 19, 0);
    lv_obj_t* l2 = lv_label_create(b2);
    lv_label_set_text(l2, "暂停");
    lv_obj_center(l2);
    _pause = l2;

    lv_obj_t* hint = lv_label_create(parent);
    lv_label_set_text(hint,
        "接线: VCC=3V3 GND SDA=GPIO4 SCL=GPIO5\n"
        "AD0=GND -> 0x68 (AD0=3V3 -> 0x69)\n"
        "与触摸共用 I2C，模块自带 4.7k 上拉更好");
    lv_obj_set_style_text_color(hint, lv_color_hex(0x808080), 0);
    lv_obj_set_width(hint, 330);
    lv_label_set_long_mode(hint, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_align(hint, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(hint, LV_ALIGN_TOP_MID, 0, 240);

    lv_obj_add_event_cb(b1, [](lv_event_t* e) {
        auto* self = static_cast<ImuView*>(lv_event_get_user_data(e));
        if (lv_event_get_code(e) == LV_EVENT_CLICKED && self->_cal_cb) self->_cal_cb();
    }, LV_EVENT_CLICKED, this);

    lv_obj_add_event_cb(b2, [](lv_event_t* e) {
        auto* self = static_cast<ImuView*>(lv_event_get_user_data(e));
        if (lv_event_get_code(e) == LV_EVENT_CLICKED && self->_pause_cb) self->_pause_cb();
    }, LV_EVENT_CLICKED, this);
}

void ImuView::set_status(const char* txt, uint32_t color)
{
    if (!_status) return;
    lv_label_set_text((lv_obj_t*)_status, txt);
    lv_obj_set_style_text_color((lv_obj_t*)_status, lv_color_hex(color), 0);
}

void ImuView::set_gyro(float x, float y, float z)
{
    if (!_gyro) return;
    char b[80];
    snprintf(b, sizeof(b), "GX %+6.1f  GY %+6.1f  GZ %+6.1f dps", x, y, z);
    lv_label_set_text((lv_obj_t*)_gyro, b);
}

void ImuView::set_accel(float x, float y, float z)
{
    if (!_accel) return;
    char b[80];
    snprintf(b, sizeof(b), "AX %+5.2f  AY %+5.2f  AZ %+5.2f g", x, y, z);
    lv_label_set_text((lv_obj_t*)_accel, b);
}

void ImuView::set_temp(float t)
{
    if (!_temp) return;
    char b[40];
    snprintf(b, sizeof(b), "温度 %+.1f C", t);
    lv_label_set_text((lv_obj_t*)_temp, b);
}

void ImuView::set_bar(int v)
{
    if (_bar) lv_bar_set_value((lv_obj_t*)_bar, v, LV_ANIM_OFF);
}

void ImuView::set_paused(bool paused)
{
    if (_pause) lv_label_set_text((lv_obj_t*)_pause, paused ? "继续" : "暂停");
}
