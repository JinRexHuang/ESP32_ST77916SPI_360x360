#pragma once
#include "../view/bt_view.h"
#include "../model/bt_model.h"

struct _lv_timer_t;
typedef struct _lv_timer_t lv_timer_t;

class BtPresenter {
public:
    void begin(BtView* view);
    void on_enter();
    void tick();

private:
    BtView*     _view  = nullptr;
    BtModel     _model;
    lv_timer_t* _timer = nullptr;
    bool        _begun = false;

    void _on_start();
    void _on_disconnect();
};
