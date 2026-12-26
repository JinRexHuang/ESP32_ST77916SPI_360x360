#include "audio_app.h"
#include "music_player.h"
#include "music_app.h"
#include <Arduino.h>

static void tone_btn_cb(lv_event_t* e) {
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;
    uint32_t freq = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    // user_data 传的是频率；AudioOut 是单例（audio_out.cpp 里定义）。
    g_audio_out.setTone(freq);
}

// 《小星星》的旋律，C4/C5 音域；350ms 一拍，句尾长音 + 小休止，最后长休止。
// 0 = 休止。旋律由 audio_out 的 task 非阻塞播放，不占用 LVGL 循环。
static const AudioNote kLittleStar[] = {
    {262,350},{262,350},{392,350},{392,350},{440,350},{440,350},{392,650},{0,80},
    {349,350},{349,350},{330,350},{330,350},{294,350},{294,350},{262,650},{0,80},
    {392,350},{392,350},{349,350},{349,350},{330,350},{330,350},{294,650},{0,80},
    {392,350},{392,350},{349,350},{349,350},{330,350},{330,350},{294,650},{0,80},
    {262,350},{262,350},{392,350},{392,350},{440,350},{440,350},{392,650},{0,80},
    {349,350},{349,350},{330,350},{330,350},{294,350},{294,350},{262,650},{0,300},
};

static void melody_btn_cb(lv_event_t* e) {
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;
    g_audio_out.playMelody(kLittleStar, sizeof(kLittleStar) / sizeof(kLittleStar[0]));
}

void AudioApp::on_enter() {
    // “音频”测试应用要用 AudioOut 的 I2S；如果后台正在放音乐，先停止音乐，
    // 否则两个 I2S 使用者会争同一个 MAX98357。
    if (g_music_player.isPlaying()) g_music_player.stop();
    MusicApp::cancelAutoNext();
    g_audio_out.begin();
}

lv_obj_t* AudioApp::ensure_screen() {
    if (_screen) return _screen;

    _screen = lv_obj_create(nullptr);
    lv_obj_set_style_bg_color(_screen, lv_color_black(), 0);

    lv_obj_t* title = lv_label_create(_screen);
    lv_label_set_text(title, "MAX98357 播放测试");
    lv_obj_set_style_text_color(title, lv_color_white(), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 38);

    lv_obj_t* hint = lv_label_create(_screen);
    lv_label_set_text(hint, "1k / 440Hz / 小星星");
    lv_obj_set_style_text_color(hint, lv_color_hex(0x888888), 0);
    lv_obj_align(hint, LV_ALIGN_TOP_MID, 0, 70);

    if (!g_audio_out.begin()) {
        lv_obj_t* err = lv_label_create(_screen);
        lv_label_set_text(err, "I2S 初始化失败");
        lv_obj_set_style_text_color(err, lv_color_hex(0xE74C3C), 0);
        lv_obj_align(err, LV_ALIGN_CENTER, 0, 0);
        return _screen;
    }

    lv_obj_t* b1 = lv_btn_create(_screen);
    lv_obj_set_size(b1, 118, 56);
    lv_obj_align(b1, LV_ALIGN_CENTER, -66, -35);
    lv_obj_t* l1 = lv_label_create(b1);
    lv_label_set_text(l1, "1kHz 响");
    lv_obj_center(l1);
    lv_obj_add_event_cb(b1, tone_btn_cb, LV_EVENT_CLICKED, (void*)(uintptr_t)1000);

    lv_obj_t* b2 = lv_btn_create(_screen);
    lv_obj_set_size(b2, 118, 56);
    lv_obj_align(b2, LV_ALIGN_CENTER, 66, -35);
    lv_obj_t* l2 = lv_label_create(b2);
    lv_label_set_text(l2, "440Hz 响");
    lv_obj_center(l2);
    lv_obj_add_event_cb(b2, tone_btn_cb, LV_EVENT_CLICKED, (void*)(uintptr_t)440);

    lv_obj_t* b3 = lv_btn_create(_screen);
    lv_obj_set_size(b3, 118, 56);
    lv_obj_align(b3, LV_ALIGN_CENTER, -66, 40);
    lv_obj_t* l3 = lv_label_create(b3);
    lv_label_set_text(l3, "小星星");
    lv_obj_center(l3);
    lv_obj_add_event_cb(b3, melody_btn_cb, LV_EVENT_CLICKED, nullptr);

    lv_obj_t* b4 = lv_btn_create(_screen);
    lv_obj_set_size(b4, 118, 56);
    lv_obj_align(b4, LV_ALIGN_CENTER, 66, 40);
    lv_obj_t* l4 = lv_label_create(b4);
    lv_label_set_text(l4, "停止");
    lv_obj_center(l4);
    lv_obj_add_event_cb(b4, tone_btn_cb, LV_EVENT_CLICKED, (void*)(uintptr_t)0);

    return _screen;
}
