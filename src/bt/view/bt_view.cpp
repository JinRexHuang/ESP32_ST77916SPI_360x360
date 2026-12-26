#include "bt_view.h"
#include <lvgl.h>
#include <cstdio>

void BtView::create(lv_obj_t* parent)
{
    lv_obj_clean(parent);
    lv_obj_set_style_bg_color(parent, lv_color_hex(0x0A0A0A), 0);
    lv_obj_set_style_bg_opa(parent, LV_OPA_COVER, 0);

    lv_obj_t* title = lv_label_create(parent);
    lv_label_set_text(title, "蓝牙");
    lv_obj_set_style_text_color(title, lv_color_white(), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);

    lv_obj_t* st = lv_label_create(parent);
    lv_label_set_text(st, "未初始化");
    lv_obj_set_style_text_color(st, lv_color_hex(0xA0A0A0), 0);
    lv_obj_align(st, LV_ALIGN_TOP_MID, 0, 48);
    _status = st;

    lv_obj_t* info = lv_label_create(parent);
    lv_label_set_text(info, "设备: -");
    lv_obj_set_style_text_color(info, lv_color_hex(0x808080), 0);
    lv_obj_align(info, LV_ALIGN_TOP_MID, 0, 80);
    _info = info;

    lv_obj_t* peer = lv_label_create(parent);
    lv_label_set_text(peer, "对端: -");
    lv_obj_set_style_text_color(peer, lv_color_hex(0x808080), 0);
    lv_obj_align(peer, LV_ALIGN_TOP_MID, 0, 104);
    _peer = peer;

    lv_obj_t* cnt = lv_label_create(parent);
    lv_label_set_text(cnt, "收 0 / 发 0 字节   连接 0 次");
    lv_obj_set_style_text_color(cnt, lv_color_hex(0xC0C0C0), 0);
    lv_obj_align(cnt, LV_ALIGN_TOP_MID, 0, 130);
    _counter = cnt;

    lv_obj_t* last = lv_label_create(parent);
    lv_label_set_text(last, "最后收到: -");
    lv_obj_set_style_text_color(last, lv_color_hex(0x2ECC71), 0);
    lv_obj_set_width(last, 300);
    lv_label_set_long_mode(last, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_align(last, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(last, LV_ALIGN_TOP_MID, 0, 158);
    _last = last;

    lv_obj_t* btn1 = lv_btn_create(parent);
    lv_obj_set_size(btn1, 110, 40);
    lv_obj_align(btn1, LV_ALIGN_TOP_MID, -62, 220);
    lv_obj_set_style_bg_color(btn1, lv_color_hex(0x2E86DE), 0);
    lv_obj_set_style_radius(btn1, 20, 0);
    lv_obj_t* l1 = lv_label_create(btn1);
    lv_label_set_text(l1, "开始广播");
    lv_obj_center(l1);

    lv_obj_t* btn2 = lv_btn_create(parent);
    lv_obj_set_size(btn2, 110, 40);
    lv_obj_align(btn2, LV_ALIGN_TOP_MID, 62, 220);
    lv_obj_set_style_bg_color(btn2, lv_color_hex(0x555555), 0);
    lv_obj_set_style_radius(btn2, 20, 0);
    lv_obj_t* l2 = lv_label_create(btn2);
    lv_label_set_text(l2, "断开");
    lv_obj_center(l2);

    lv_obj_t* hint = lv_label_create(parent);
    lv_label_set_text(hint,
        "用 nRF Connect 连接设备，\n向 RX 写任意文本，\n设备会从 TX 原样通知回来");
    lv_obj_set_style_text_color(hint, lv_color_hex(0x909090), 0);
    lv_obj_set_width(hint, 320);
    lv_label_set_long_mode(hint, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_align(hint, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(hint, LV_ALIGN_TOP_MID, 0, 275);

    lv_obj_add_event_cb(btn1, [](lv_event_t* e) {
        auto* self = static_cast<BtView*>(lv_event_get_user_data(e));
        if (lv_event_get_code(e) == LV_EVENT_CLICKED && self->_start_cb) self->_start_cb();
    }, LV_EVENT_CLICKED, this);

    lv_obj_add_event_cb(btn2, [](lv_event_t* e) {
        auto* self = static_cast<BtView*>(lv_event_get_user_data(e));
        if (lv_event_get_code(e) == LV_EVENT_CLICKED && self->_disc_cb) self->_disc_cb();
    }, LV_EVENT_CLICKED, this);
}

void BtView::set_status(const char* txt, uint32_t color)
{
    if (!_status) return;
    lv_label_set_text((lv_obj_t*)_status, txt);
    lv_obj_set_style_text_color((lv_obj_t*)_status, lv_color_hex(color), 0);
}

void BtView::set_info(const char* txt)
{
    if (_info) lv_label_set_text((lv_obj_t*)_info, txt);
}

void BtView::set_peer(const char* txt)
{
    if (_peer) lv_label_set_text((lv_obj_t*)_peer, txt);
}

void BtView::set_counter(uint32_t rx, uint32_t tx, uint32_t connects)
{
    if (!_counter) return;
    char buf[80];
    snprintf(buf, sizeof(buf), "收 %lu / 发 %lu 字节   连接 %lu 次",
             (unsigned long)rx, (unsigned long)tx, (unsigned long)connects);
    lv_label_set_text((lv_obj_t*)_counter, buf);
}

void BtView::set_last(const char* txt)
{
    if (!_last) return;
    char buf[80];
    snprintf(buf, sizeof(buf), "最后收到: %s", txt);
    lv_label_set_text((lv_obj_t*)_last, buf);
}
