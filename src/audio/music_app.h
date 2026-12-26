#pragma once
#include "../core/app.h"

// 桌面“音乐”应用：列出本地 /music/*.mp3 和 /music/playlist.txt 中的 HTTP 曲目，
// 点列表播放，支持上一首/下一首/自动下一首；底部音量滑条。
class MusicApp : public App {
public:
    const char* name() const override { return "音乐"; }
    const char* icon() const override { return LV_SYMBOL_PLAY; }

    lv_obj_t* ensure_screen() override;
    void on_enter() override;
    void on_exit() override;
    void tick();               // main loop 中调用：一首播完后自动下一首
    static void cancelAutoNext(); // 其他应用抢占音频时，取消后台自动下一首

private:
    lv_obj_t* _screen = nullptr;
    lv_obj_t* _list = nullptr;
};
