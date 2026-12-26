#pragma once
#include "../core/app.h"
#include "audio_out.h"

class AudioApp : public App {
public:
    const char* name() const override { return "音频"; }
    const char* icon() const override { return LV_SYMBOL_AUDIO; }

    lv_obj_t* ensure_screen() override;
    void on_enter() override;
    void on_exit() override { g_audio_out.setTone(0); }

private:
    lv_obj_t* _screen = nullptr;
};
