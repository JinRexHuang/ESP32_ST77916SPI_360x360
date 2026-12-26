#pragma once
#include "../view/browser_view.h"
#include "../model/browser_model.h"

struct _lv_timer_t;
typedef struct _lv_timer_t lv_timer_t;

class BrowserPresenter {
public:
    void begin(BrowserView* view);
    void on_enter();
    void tick();

private:
    BrowserView* _view  = nullptr;
    BrowserModel _model;
    lv_timer_t*  _timer = nullptr;
    bool         _begun = false;
    uint32_t     _lastWifiMs = 0;

    void _on_test();
};
