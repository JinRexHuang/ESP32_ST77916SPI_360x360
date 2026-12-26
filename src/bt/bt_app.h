#pragma once
#include "../core/app.h"
#include "view/bt_view.h"
#include "presenter/bt_presenter.h"

class BtApp : public App {
public:
    const char* name() const override { return "蓝牙"; }
    const char* icon() const override { return LV_SYMBOL_BLUETOOTH; }

    lv_obj_t* ensure_screen() override;
    void on_enter() override;
    void on_exit()  override;

private:
    BtView      _view;
    BtPresenter _presenter;
    lv_obj_t*   _screen = nullptr;
    bool        _built  = false;
};
