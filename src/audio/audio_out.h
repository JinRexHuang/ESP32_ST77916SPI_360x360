#pragma once
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

// 一个音符：频率 Hz（0 = 休止）和持续时间 ms。
struct AudioNote {
    uint16_t hz;
    uint16_t ms;
};

// MAX98357 I2S 播放（鹿小班 ICS43434 + MAX98357 一体板）。
// 引脚约定：
//   ESP32 GPIO17 -> 板 BCLK 和 SCK（板子的两个位时钟脚并到同一个 I2S BCLK）
//   ESP32 GPIO18 -> 板 LRCLK 和 WS（两个帧时钟脚并到同一个 I2S LRC）
//   ESP32 GPIO21 -> 板 DIN（MAX98357 数据输入）
//   ESP32 GPIO13 -> 板 SD（ICS43434 数据输出；播放测试暂不使用）
//   ESP32 5V/GND -> 板 VCC/GND；喇叭接 1.25-2P SPK 座
// 目前只实现播放；麦克风采集下一步用同一 I2S 或第二路 I2S 做。
class AudioOut {
public:
    bool begin();                         // 初始化 I2S 并启动音频任务
    void end();                           // 停止任务并释放 I2S（给 MP3 库用）
    void setTone(uint32_t frequency);     // Hz；0 = 静音
    void playMelody(const AudioNote* notes, size_t count); // 播放音符序列（非阻塞）
    bool isReady() const { return _ready; }

private:
    bool _ready = false;
    TaskHandle_t _task = nullptr;
    static void task(void* arg);
};

// 单例：桌面只有一个音频测试应用。
extern AudioOut g_audio_out;
