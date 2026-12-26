#pragma once
#include <Arduino.h>
#include <Wire.h>

struct ImuSample {
    float    ax, ay, az;   // g
    float    gx, gy, gz;   // deg/s
    float    temp;         // C
    uint32_t tMs;
};

// Minimal MPU-9250 / MPU-6500 / MPU-9255 driver.
// Only the accel + gyro + temperature registers are used; the AK8963
// magnetometer inside the MPU-9250 is not enabled (needs bypass mode).
class Mpu9250 {
public:
    bool begin(TwoWire& wire = Wire, int sda = -1, int scl = -1);
    bool present() const { return _addr != 0; }
    uint8_t address() const { return _addr; }
    uint8_t whoAmI() const { return _who; }
    const char* chipName() const;
    bool read(ImuSample& s);
    // Blocking: averages `samples` readings while the board is still.
    bool calibrateGyro(uint16_t samples, float& bx, float& by, float& bz);

private:
    TwoWire* _wire = nullptr;
    uint8_t  _addr = 0;
    uint8_t  _who  = 0;
    float    _gyroScale  = 131.0f;    // +/-250 dps
    float    _accelScale = 16384.0f;  // +/-2 g

    bool writeReg(uint8_t reg, uint8_t val);
    bool readRegs(uint8_t reg, uint8_t* buf, uint8_t len);
};
