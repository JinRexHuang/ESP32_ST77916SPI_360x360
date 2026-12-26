#include "power_manager.h"

#include <Arduino.h>
#include <WiFi.h>
#include <BLEDevice.h>
#include <esp_sleep.h>

static volatile bool s_shutdownRequested = false;

void PowerManager::requestShutdown() {
    s_shutdownRequested = true;
}

bool PowerManager::takeRequest() {
    if (!s_shutdownRequested) return false;
    s_shutdownRequested = false;
    return true;
}

void PowerManager::enterDeepSleep() {
    Serial.println("[power] radios off, entering deep sleep");

    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    if (BLEDevice::getInitialized()) {
        BLEDevice::deinit(true);
    }

    Serial.flush();
    Serial.println("[power] deep sleep now (press RST to boot again)");
    delay(30);
    esp_deep_sleep_start();
}
