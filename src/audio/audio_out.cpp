#include "audio_out.h"
#include <I2S.h>
#include <math.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

static volatile uint32_t s_frequency = 0;
static const AudioNote* volatile s_melody = nullptr;
static volatile size_t s_melodyCount = 0;
static volatile size_t s_melodyIndex = 0;
static volatile uint32_t s_melodyStart = 0;
static volatile bool s_run = false;
static volatile bool s_running = false;

AudioOut g_audio_out;

bool AudioOut::begin() {
    if (_ready) return true;

    // Arduino-ESP32 I2S 类的默认引脚是 14/27/26（不适合本板），必须在 begin()
    // 之前 setAllPins。5 参数顺序：
    //   (SCK/BCLK, FS/LRC, SD, SD_OUT, SD_IN)
    // 只做播放：SD 和 SD_OUT 都是 GPIO21，SD_IN = -1。
    I2S.setAllPins(17, 18, 21, 21, -1);

    if (!I2S.begin(I2S_PHILIPS_MODE, 16000, 16)) {
        Serial.println("[audio] I2S.begin failed");
        return false;
    }

    s_run = true;
    s_running = true;
    _ready = true;
    BaseType_t ok = xTaskCreatePinnedToCore(task, "audio", 4096, this, 1, &_task, 0);
    if (ok != pdPASS) {
        Serial.println("[audio] xTaskCreate failed");
        _ready = false;
        s_running = false;
        return false;
    }

    Serial.println("[audio] MAX98357 ready: BCLK=17 LRC=18 DIN=21, 16kHz/16-bit");
    return true;
}

void AudioOut::end() {
    if (!s_run && !_ready) return;
    s_frequency = 0;
    s_melody = nullptr;
    s_run = false;

    // 让 task 自己退出，避免在 I2S.write 内部被强行删除时持有 I2S 锁。
    for (int i = 0; i < 200 && s_running; i++) {
        vTaskDelay(pdMS_TO_TICKS(5));
    }
    if (_task) {
        vTaskDelete(_task);
        _task = nullptr;
    }
    s_running = false;
    I2S.end();
    _ready = false;
    Serial.println("[audio] AudioOut ended; I2S released for MP3");
}

void AudioOut::setTone(uint32_t frequency) {
    s_melody = nullptr;                 // 手动单音会取消正在播放的旋律
    s_frequency = frequency;
    Serial.printf("[audio] tone %lu Hz\n", (unsigned long)frequency);
}

void AudioOut::playMelody(const AudioNote* notes, size_t count) {
    if (!notes || count == 0) {
        setTone(0);
        return;
    }
    s_melody = nullptr;
    s_melodyCount = count;
    s_melodyIndex = 0;
    s_melodyStart = millis();
    s_frequency = notes[0].hz;
    s_melody = notes;
    Serial.printf("[audio] melody start: %u notes\n", (unsigned)count);
}

void AudioOut::task(void* arg) {
    AudioOut* self = (AudioOut*)arg;
    Serial.println("[audio] task started");

    // 32 点正弦表；原来 4000 太保守，很多小板几乎听不见，测试先用 12000。
    int16_t table[32];
    for (int i = 0; i < 32; i++) {
        table[i] = (int16_t)(sinf((2.0f * PI * i) / 32.0f) * 12000.0f);
    }

    uint32_t phase = 0;
    uint32_t frames = 0;
    uint32_t lastLog = millis();
    while (s_run) {
        // 非阻塞地推进旋律：时间到了就换下一个音符。
        if (s_melody != nullptr && s_melodyIndex < s_melodyCount) {
            if (millis() - s_melodyStart >= s_melody[s_melodyIndex].ms) {
                s_melodyIndex++;
                s_melodyStart = millis();
                if (s_melodyIndex < s_melodyCount) {
                    s_frequency = s_melody[s_melodyIndex].hz;
                } else {
                    s_frequency = 0;
                    s_melody = nullptr;
                    Serial.println("[audio] melody done");
                }
            }
        }

        uint32_t f = s_frequency;
        int16_t sample = 0;
        if (f != 0) {
            phase += (uint32_t)(((uint64_t)f * (1ULL << 32)) / 16000ULL);
            sample = table[(phase >> 27) & 31];
        }

        // Philips I2S 是左右两个 slot；MAX98357 单声道也能工作，两个都写相同值。
        I2S.write(sample);
        I2S.write(sample);
        frames += 2;

        // 诊断日志：证明音频 task 没有被 I2S.write 堵死。每 5 秒一行。
        if (millis() - lastLog >= 5000) {
            lastLog = millis();
            Serial.printf("[audio] task frames=%lu freq=%lu\n",
                          (unsigned long)frames, (unsigned long)s_frequency);
        }
    }
    self->_task = nullptr;
    s_running = false;
    vTaskDelete(nullptr);
}
