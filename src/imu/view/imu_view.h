#pragma once
#include <Arduino.h>
#include <functional>

struct _lv_obj_t;
typedef struct _lv_obj_t lv_obj_t;

class ImuView {
public:
    using EventCb = std::function<void()>;

    void create(lv_obj_t* parent);

    void on_calibrate(EventCb cb) { _cal_cb = cb; }
    void on_pause(EventCb cb)     { _pause_cb = cb; }

    void set_status(const char* txt, uint32_t color);
    void set_gyro(float x, float y, float z);
    void set_accel(float x, float y, float z);
    void set_temp(float t);
    void set_bar(int v);
    void set_paused(bool paused);

private:
    void* _status  = nullptr;
    void* _gyro    = nullptr;
    void* _accel   = nullptr;
    void* _temp    = nullptr;
    void* _bar     = nullptr;
    void* _pause   = nullptr;

    EventCb _cal_cb;
    EventCb _pause_cb;
};
