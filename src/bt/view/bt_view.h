#pragma once
#include <Arduino.h>
#include <functional>

struct _lv_obj_t;
typedef struct _lv_obj_t lv_obj_t;

class BtView {
public:
    using EventCb = std::function<void()>;

    void create(lv_obj_t* parent);

    void on_start_clicked(EventCb cb)      { _start_cb = cb; }
    void on_disconnect_clicked(EventCb cb) { _disc_cb  = cb; }

    void set_status(const char* txt, uint32_t color);
    void set_info(const char* txt);
    void set_peer(const char* txt);
    void set_counter(uint32_t rx, uint32_t tx, uint32_t connects);
    void set_last(const char* txt);

private:
    void* _status  = nullptr;
    void* _info    = nullptr;
    void* _peer    = nullptr;
    void* _counter = nullptr;
    void* _last    = nullptr;

    EventCb _start_cb;
    EventCb _disc_cb;
};
