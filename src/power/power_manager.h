#pragma once

// 关机请求与深度睡眠。
// ESP32-S3-DevKitC-1 没有可控的电源芯片，软件只能进入 deep sleep：
// 背光、屏、WiFi/BLE 都关闭，但 USB/3V3 仍供电；按 RST/断电再上电可重启。
// 如果以后用带 PMIC 或电源锁存 MOSFET 的板子，在 enterDeepSleep() 里
// 先拉低 PMIC 的 PWRON/电源保持脚，再 esp_deep_sleep_start()。
class PowerManager {
public:
    static void requestShutdown();   // 任意上下文调用；只置位，不阻塞
    static bool takeRequest();       // loop() 中取走请求
    static void enterDeepSleep();    // 关无线电、flush，然后 deep sleep，不返回
};
