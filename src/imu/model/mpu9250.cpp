#include "mpu9250.h"

static constexpr uint8_t REG_SMPLRT_DIV   = 0x19;
static constexpr uint8_t REG_CONFIG       = 0x1A;
static constexpr uint8_t REG_GYRO_CONFIG  = 0x1B;
static constexpr uint8_t REG_ACCEL_CONFIG = 0x1C;
static constexpr uint8_t REG_ACCEL_CONFIG2= 0x1D;
static constexpr uint8_t REG_ACCEL_XOUT_H = 0x3B;
static constexpr uint8_t REG_PWR_MGMT_1   = 0x6B;
static constexpr uint8_t REG_PWR_MGMT_2   = 0x6C;
static constexpr uint8_t REG_WHO_AM_I     = 0x75;

bool Mpu9250::writeReg(uint8_t reg, uint8_t val)
{
    if (!_wire || !_addr) return false;
    _wire->beginTransmission(_addr);
    _wire->write(reg);
    _wire->write(val);
    return _wire->endTransmission() == 0;
}

bool Mpu9250::readRegs(uint8_t reg, uint8_t* buf, uint8_t len)
{
    if (!_wire || !_addr) return false;
    _wire->beginTransmission(_addr);
    _wire->write(reg);
    if (_wire->endTransmission(false) != 0) return false;
    if (_wire->requestFrom(_addr, len) != len) return false;
    for (uint8_t i = 0; i < len; i++) buf[i] = _wire->read();
    return true;
}

bool Mpu9250::begin(TwoWire& wire, int sda, int scl)
{
    _wire = &wire;
    if (sda >= 0) {
        _wire->begin(sda, scl, 100000);
        _wire->setTimeOut(20);
    }

    _addr = 0;
    _who  = 0;

    for (uint8_t a : { 0x68, 0x69 }) {
        uint8_t who = 0;
        _addr = a;
        if (readRegs(REG_WHO_AM_I, &who, 1)) {
            // 0x70 = MPU6500, 0x71 = MPU9250, 0x73 = MPU9255
            if (who == 0x70 || who == 0x71 || who == 0x73) {
                _who = who;
                break;
            }
        }
        _addr = 0;
    }
    if (!_addr) return false;

    writeReg(REG_PWR_MGMT_1, 0x80);   // reset
    delay(100);
    writeReg(REG_PWR_MGMT_1, 0x01);   // PLL with X gyro reference
    delay(10);
    writeReg(REG_PWR_MGMT_2, 0x00);   // enable accel + gyro
    writeReg(REG_CONFIG, 0x03);       // DLPF ~44 Hz
    writeReg(REG_SMPLRT_DIV, 0x04);   // 1 kHz / 5 = 200 Hz
    writeReg(REG_GYRO_CONFIG, 0x00);  // +/-250 dps
    writeReg(REG_ACCEL_CONFIG, 0x00); // +/-2 g
    writeReg(REG_ACCEL_CONFIG2, 0x03);
    return true;
}

const char* Mpu9250::chipName() const
{
    switch (_who) {
        case 0x70: return "MPU6500";
        case 0x71: return "MPU9250";
        case 0x73: return "MPU9255";
        default:   return "MPU?";
    }
}

bool Mpu9250::read(ImuSample& s)
{
    uint8_t b[14];
    if (!readRegs(REG_ACCEL_XOUT_H, b, sizeof(b))) return false;

    int16_t ax = (int16_t)((b[0]  << 8) | b[1]);
    int16_t ay = (int16_t)((b[2]  << 8) | b[3]);
    int16_t az = (int16_t)((b[4]  << 8) | b[5]);
    int16_t tp = (int16_t)((b[6]  << 8) | b[7]);
    int16_t gx = (int16_t)((b[8]  << 8) | b[9]);
    int16_t gy = (int16_t)((b[10] << 8) | b[11]);
    int16_t gz = (int16_t)((b[12] << 8) | b[13]);

    s.ax = ax / _accelScale;
    s.ay = ay / _accelScale;
    s.az = az / _accelScale;
    s.gx = gx / _gyroScale;
    s.gy = gy / _gyroScale;
    s.gz = gz / _gyroScale;
    s.temp = tp / 333.87f + 21.0f;
    s.tMs = millis();
    return true;
}

bool Mpu9250::calibrateGyro(uint16_t samples, float& bx, float& by, float& bz)
{
    if (!_addr || samples == 0) return false;

    double sx = 0, sy = 0, sz = 0;
    uint16_t n = 0;
    for (uint16_t i = 0; i < samples; i++) {
        ImuSample s;
        if (read(s)) {
            sx += s.gx;
            sy += s.gy;
            sz += s.gz;
            n++;
        }
        delay(5);
    }
    if (!n) return false;
    bx = (float)(sx / n);
    by = (float)(sy / n);
    bz = (float)(sz / n);
    return true;
}
