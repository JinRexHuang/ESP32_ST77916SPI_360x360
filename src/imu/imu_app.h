#pragma once
#include "../core/app.h"
#include "view/imu_view.h"
#include "presenter/imu_presenter.h"

class ImuApp : public App {
public:
    const char* name() const override { return "陀螺仪"; }
    const char* icon() const override { return LV_SYMBOL_GPS; }

    lv_obj_t* ensure_screen() override;
    void on_enter() override;
    void on_exit()  override;

private:
    ImuView      _view;
    ImuPresenter _presenter;
    lv_obj_t*    _screen = nullptr;
    bool         _built  = false;
};
