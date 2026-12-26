#pragma once
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

class AudioOutputI2S;

// MP3 播放器：从 LittleFS 的 /music/*.mp3 读取，经 ESP8266Audio 解码，
// 直接输出到 MAX98357（I2S: BCLK=17, LRC=18, DIN=21）。
// 它接管 I2S 前会先调用 g_audio_out.end() 释放 AudioOut 的 I2S；
// 播放结束后由 AudioApp::on_enter() 重新初始化 AudioOut。
class MusicPlayer {
public:
    bool play(const char* path);   // 开始播放；会先停止当前曲目
    void stop();                   // 请求停止并等待任务退出（最多约 1 秒）
    bool isPlaying() const { return _playing; }
    void setVolume(float v);       // 0.0..1.0，立即作用于当前 MP3 输出
    float volume() const { return _volume; }

private:
    static void task(void* arg);

    volatile bool _playing = false;
    volatile bool _stop = false;
    TaskHandle_t _task = nullptr;
    String _path;
    volatile float _volume = 0.20f;   // 默认 20%，避免一开机就太响
    AudioOutputI2S* _output = nullptr;
};

extern MusicPlayer g_music_player;
