#include "music_player.h"
#include "audio_out.h"
#include <LittleFS.h>
#include <WiFi.h>
#include <AudioFileSource.h>
#include <AudioFileSourceBuffer.h>
#include <AudioFileSourceLittleFS.h>
#include <AudioFileSourceHTTPStream.h>
#include <AudioGeneratorMP3.h>
#include <AudioOutputI2S.h>
#include <AudioLogger.h>

MusicPlayer g_music_player;

bool MusicPlayer::play(const char* path) {
    if (!path || !*path) return false;

    const bool isHttp = (strncmp(path, "http://", 7) == 0);
    if (isHttp && WiFi.status() != WL_CONNECTED) {
        Serial.println("[mp3] http requested but WiFi is not connected");
        return false;
    }

    if (_playing) {
        stop();
        if (_playing) {
            Serial.println("[mp3] previous track is still stopping");
            return false;
        }
    }

    // 释放 Arduino I2S（AudioOut task），否则 ESP8266Audio 的 AudioOutputI2S
    // 会和它争同一个 I2S 控制器。
    g_audio_out.end();

    _path = path;
    _stop = false;
    _playing = true;
    // HTTPClient + MP3 解码比纯本地播放需要更大的栈；8192 可能栈溢出重启。
    // 注意：不能把 MP3 任务固定在 core0 的优先级 1。HTTP/Python 文件服务器
    // 读取在 AudioFileSourceHTTPStream 里会较长时间占用 CPU，IDLE0 无法喂
    // task watchdog，约 5 秒后会出现
    //   task_wdt: IDLE0 (CPU 0) ... CPU 0: mp3 ... Aborting
    // 放到 core1 后，Arduino loop 的 delay(5) 仍能让 IDLE1 运行并喂狗；
    // 串口实测 free heap/stack 足够，所以这是 watchdog 而不是内存/栈溢出。
    BaseType_t ok = xTaskCreatePinnedToCore(task, "mp3", 12288, this, 1, &_task, 1);
    if (ok != pdPASS) {
        _playing = false;
        _task = nullptr;
        Serial.println("[mp3] xTaskCreate failed");
        return false;
    }

    Serial.printf("[mp3] play %s\n", path);
    return true;
}

void MusicPlayer::setVolume(float v) {
    if (v < 0.0f) v = 0.0f;
    if (v > 1.0f) v = 1.0f;
    _volume = v;
    if (_output) _output->SetGain(_volume);
    Serial.printf("[mp3] volume %.2f\n", (double)_volume);
}

void MusicPlayer::stop() {
    if (!_playing) return;
    _stop = true;
    // 不在这里 delete mp3 对象；task 自己退出并释放，避免竞争。
    for (int i = 0; i < 200 && _playing; i++) {
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

void MusicPlayer::task(void* arg) {
    MusicPlayer* self = (MusicPlayer*)arg;
    const char* path = self->_path.c_str();
    const bool isHttp = (strncmp(path, "http://", 7) == 0);
    audioLogger = &Serial;
    Serial.printf("[mp3] free heap before=%u\n", (unsigned)ESP.getFreeHeap());

    AudioOutputI2S* out = new AudioOutputI2S();
    if (!out) {
        self->_playing = false;
        self->_task = nullptr;
        vTaskDelete(nullptr);
        return;
    }
    out->SetPinout(17, 18, 21);
    out->SetGain(self->_volume);         // 默认 0.20，可由 MusicApp 音量滑条修改
    self->_output = out;

    AudioFileSource* src = nullptr;
    bool srcOk = false;
    if (isHttp) {
        AudioFileSourceHTTPStream* h = new AudioFileSourceHTTPStream();
        if (h) {
            h->SetReconnect(5, 1000);
            srcOk = h->open(path);
            src = h;
        }
    } else {
        AudioFileSourceLittleFS* f = new AudioFileSourceLittleFS(path);
        if (f) {
            srcOk = f->isOpen();
            src = f;
        }
    }
    if (!src || !srcOk) {
        Serial.printf("[mp3] cannot open %s\n", path);
        delete src;
        self->_output = nullptr;
        delete out;
        self->_playing = false;
        self->_task = nullptr;
        vTaskDelete(nullptr);
        return;
    }

    // 网络流必须经过 AudioFileSourceBuffer，避免 HTTP 读取的抖动让 MP3 解码
    // 读不到数据而卡死/看门狗复位。4KB 缓冲；本地文件也一起用。
    AudioFileSourceBuffer* buf = new AudioFileSourceBuffer(src, 4096);
    if (!buf) {
        Serial.println("[mp3] buffer alloc failed");
        delete src;
        self->_output = nullptr;
        delete out;
        self->_playing = false;
        self->_task = nullptr;
        vTaskDelete(nullptr);
        return;
    }

    AudioGeneratorMP3* mp3 = new AudioGeneratorMP3();
    bool ok = mp3 && mp3->begin(buf, out);
    Serial.printf("[mp3] decoder begin=%d\n", ok ? 1 : 0);
    Serial.printf("[mp3] free heap after begin=%u, stack free=%u\n",
                  (unsigned)ESP.getFreeHeap(),
                  (unsigned)uxTaskGetStackHighWaterMark(nullptr));
    if (ok) {
        while (!self->_stop && mp3->isRunning()) {
            if (!mp3->loop()) {
                mp3->stop();
                break;
            }
            vTaskDelay(1);
        }
        mp3->stop();
    }

    delete mp3;
    delete buf;
    delete src;
    self->_output = nullptr;
    delete out;
    self->_playing = false;
    self->_task = nullptr;
    Serial.println("[mp3] ended");
    vTaskDelete(nullptr);
}
