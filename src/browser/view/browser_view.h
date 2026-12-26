#pragma once
#include <Arduino.h>
#include <functional>

struct _lv_obj_t;
typedef struct _lv_obj_t lv_obj_t;

class BrowserView {
public:
    using EventCb = std::function<void()>;

    void create(lv_obj_t* parent);

    void on_test(EventCb cb) { _test_cb = cb; }

    String url() const;
    void   set_url(const char* u);

    void set_wifi_status(const char* txt);
    void set_result(const char* txt);

private:
    void* _url    = nullptr;
    void* _kb     = nullptr;
    void* _result = nullptr;
    void* _label  = nullptr;
    void* _wifi   = nullptr;
    void* _done   = nullptr;

    EventCb _test_cb;

    void _show_keyboard(bool show);
};
