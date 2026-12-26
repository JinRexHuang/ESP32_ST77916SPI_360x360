#pragma once
#include "../view/imu_view.h"
#include "../model/mpu9250.h"

struct _lv_timer_t;
typedef struct _lv_timer_t lv_timer_t;

class ImuPresenter {
public:
    void begin(ImuView* view);
    void on_enter();
    void on_exit();
    void tick();

private:
    ImuView*    _view      = nullptr;
    Mpu9250     _model;
    lv_timer_t* _timer     = nullptr;
    bool        _begun     = false;
    bool        _active    = false;
    bool        _paused    = false;
    uint32_t    _lastRetry = 0;
    float       _bx = 0, _by = 0, _bz = 0;

    void _on_calibrate();
    void _on_pause();
};
