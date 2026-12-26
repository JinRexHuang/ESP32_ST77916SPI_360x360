#pragma once
#include <Arduino.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

struct BrowserResult {
    bool     done  = false;
    bool     ok    = false;
    int      code  = 0;
    int      bytes = 0;
    uint32_t ms    = 0;
    char     error[48] = {0};
    char     body[512] = {0};
};

// Runs HTTP GET requests in a worker task so the LVGL loop is never blocked
// for the several seconds a DNS/TCP/HTTP round trip can take.
class BrowserModel {
public:
    void begin();
    bool request(const String& url);   // false when a request is already running
    bool busy() const { return _busy; }
    bool poll(BrowserResult& out);     // true when a new result is ready

private:
    static void taskEntry(void* arg);
    void taskLoop();

    QueueHandle_t     _q    = nullptr;
    SemaphoreHandle_t _lock = nullptr;
    BrowserResult     _res;
    volatile bool     _busy   = false;
    volatile bool     _hasNew = false;
    TaskHandle_t      _task   = nullptr;
};
