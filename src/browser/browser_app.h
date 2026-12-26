#pragma once
#include "../core/app.h"
#include "view/browser_view.h"
#include "presenter/browser_presenter.h"

class BrowserApp : public App {
public:
    const char* name() const override { return "浏览器"; }
    const char* icon() const override { return LV_SYMBOL_DRIVE; }

    lv_obj_t* ensure_screen() override;
    void on_enter() override;
    void on_exit()  override;

private:
    BrowserView      _view;
    BrowserPresenter _presenter;
    lv_obj_t*        _screen = nullptr;
    bool             _built  = false;
};
