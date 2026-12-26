#pragma once
#include "../core/app.h"
#include "view/wifi_view.h"
#include "presenter/wifi_presenter.h"

class WifiApp : public App {
public:
    const char* name() const override { return "WiFi"; }
    const char* icon() const override { return LV_SYMBOL_WIFI; }

    lv_obj_t* ensure_screen() override;
    void on_enter() override;
    void on_exit()  override;

private:
    WifiView      _view;
    WifiPresenter _presenter;
    lv_obj_t*     _screen = nullptr;
    bool          _built  = false;
};