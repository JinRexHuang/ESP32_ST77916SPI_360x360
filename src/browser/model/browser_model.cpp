#include "browser_model.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <cstring>
#include <cstdio>

static constexpr int URL_MAX = 128;

void BrowserModel::begin()
{
    if (_task) return;

    _q = xQueueCreate(2, URL_MAX);
    _lock = xSemaphoreCreateMutex();
    xTaskCreatePinnedToCore(taskEntry, "http", 8192, this, 1, &_task, 0);
}

void BrowserModel::taskEntry(void* arg)
{
    static_cast<BrowserModel*>(arg)->taskLoop();
}

void BrowserModel::taskLoop()
{
    char url[URL_MAX];

    for (;;) {
        if (xQueueReceive(_q, url, portMAX_DELAY) != pdTRUE) continue;

        BrowserResult r;
        uint32_t t0 = millis();

        if (WiFi.status() != WL_CONNECTED) {
            strncpy(r.error, "WiFi 未连接", sizeof(r.error) - 1);
        } else {
            HTTPClient http;
            http.setTimeout(8000);
            http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
            http.setUserAgent("ESP32S3-UI/1.0");

            if (!http.begin(String(url))) {
                strncpy(r.error, "URL 无效", sizeof(r.error) - 1);
            } else {
                int code = http.GET();
                r.code = code;
                if (code > 0) {
                    r.ok = (code >= 200 && code < 400);

                    int len = http.getSize();
                    WiFiClient* stream = http.getStreamPtr();
                    size_t cap = sizeof(r.body) - 1;
                    size_t n = 0;
                    uint32_t t1 = millis();

                    while (http.connected() && n < cap && (millis() - t1 < 5000)) {
                        size_t avail = stream->available();
                        if (avail) {
                            int c = stream->read();
                            if (c < 0) break;
                            r.body[n++] = (char)c;
                        } else {
                            if (len >= 0 && (int)n >= len) break;
                            delay(2);
                        }
                    }
                    r.body[n] = 0;
                    r.bytes = (int)n;
                } else {
                    snprintf(r.error, sizeof(r.error), "请求失败 (%d)", code);
                }
                http.end();
            }
        }

        r.done = true;
        r.ms = millis() - t0;

        xSemaphoreTake(_lock, portMAX_DELAY);
        _res = r;
        _hasNew = true;
        xSemaphoreGive(_lock);

        _busy = false;
    }
}

bool BrowserModel::request(const String& url)
{
    if (!_q || _busy) return false;

    char buf[URL_MAX];
    strncpy(buf, url.c_str(), sizeof(buf) - 1);
    buf[sizeof(buf) - 1] = 0;

    _busy = true;
    if (xQueueSend(_q, buf, 0) != pdTRUE) {
        _busy = false;
        return false;
    }
    return true;
}

bool BrowserModel::poll(BrowserResult& out)
{
    bool has = false;
    if (!_lock) return false;

    xSemaphoreTake(_lock, portMAX_DELAY);
    if (_hasNew) {
        out = _res;
        _hasNew = false;
        has = true;
    }
    xSemaphoreGive(_lock);
    return has;
}
