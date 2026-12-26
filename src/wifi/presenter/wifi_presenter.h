#pragma once
#include "../view/wifi_view.h"
#include "../model/wifi_model.h"

struct _lv_timer_t;
typedef struct _lv_timer_t lv_timer_t;

class WifiPresenter {
public:
    void begin(WifiView* view);   // bind view, register callbacks, start 200ms poll
    void tick();                  // driven by the LVGL timer

private:
    WifiView*  _view     = nullptr;
    WifiModel  _model;
    bool       _scanning = false;
    lv_timer_t* _timer   = nullptr;
    bool        _begun   = false;

    bool       _connecting   = false;
    uint32_t   _connectStart = 0;

    void _on_scan_clicked();
    void _on_switch_changed();
};
