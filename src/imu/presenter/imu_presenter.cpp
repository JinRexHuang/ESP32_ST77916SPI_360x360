#include "imu_presenter.h"
#include <lvgl.h>

// The MPU-9250 is on its own I2C controller (Wire1: SDA=GPIO15, SCL=GPIO16)
// so its polling / missing-device probes can never disturb the touch bus
// (Wire: SDA=GPIO4, SCL=GPIO5).
static constexpr int IMU_SDA = 15;
static constexpr int IMU_SCL = 16;
#include <math.h>
#include <cstdio>

static ImuPresenter* g_imu = nullptr;

void ImuPresenter::begin(ImuView* view)
{
    if (_begun) return;
    _begun = true;
    _view = view;
    _active = true;
    g_imu = this;

    _view->on_calibrate([this]() { _on_calibrate(); });
    _view->on_pause([this]() { _on_pause(); });

    if (_model.begin(Wire1, 15, 16)) {
        char b[48];
        snprintf(b, sizeof(b), "%s @0x%02X", _model.chipName(), _model.address());
        _view->set_status(b, 0x2ECC71);
    } else {
        _view->set_status("未检测到 (查 0x68/0x69、SDA/SCL)", 0xE74C3C);
    }

    lv_timer_create([](lv_timer_t*) {
        if (g_imu) g_imu->tick();
    }, 100, nullptr);
}

void ImuPresenter::on_enter()
{
    _active = true;
    if (!_model.present()) {
        if (_model.begin(Wire1, 15, 16)) {
            char b[48];
            snprintf(b, sizeof(b), "%s @0x%02X", _model.chipName(), _model.address());
            _view->set_status(b, 0x2ECC71);
        }
    }
}

void ImuPresenter::_on_calibrate()
{
    if (!_model.present()) return;

    _view->set_status("校准中，保持静止...", 0xF39C12);
    float bx = 0, by = 0, bz = 0;
    if (_model.calibrateGyro(100, bx, by, bz)) {
        _bx = bx;
        _by = by;
        _bz = bz;
        char b[64];
        snprintf(b, sizeof(b), "校准完成  GZ零偏 %+.2f dps", _bz);
        _view->set_status(b, 0x2ECC71);
    } else {
        _view->set_status("校准失败", 0xE74C3C);
    }
}

void ImuPresenter::_on_pause()
{
    _paused = !_paused;
    _view->set_paused(_paused);
    _view->set_status(_paused ? "已暂停" : "运行中", _paused ? 0x909090 : 0x2ECC71);
}

void ImuPresenter::on_exit()
{
    _active = false;
}

void ImuPresenter::tick()
{
    if (!_view || !_active) return;

    if (!_model.present()) {
        uint32_t now = millis();
        if (now - _lastRetry > 2000) {
            _lastRetry = now;
            if (_model.begin(Wire1, 15, 16)) {
                char b[48];
                snprintf(b, sizeof(b), "%s @0x%02X", _model.chipName(), _model.address());
                _view->set_status(b, 0x2ECC71);
            }
        }
        return;
    }

    if (_paused) return;

    ImuSample s;
    if (!_model.read(s)) {
        _view->set_status("读取失败 (I2C)", 0xE74C3C);
        return;
    }

    float gx = s.gx - _bx;
    float gy = s.gy - _by;
    float gz = s.gz - _bz;

    _view->set_gyro(gx, gy, gz);
    _view->set_accel(s.ax, s.ay, s.az);
    _view->set_temp(s.temp);

    float mag = sqrtf(gx * gx + gy * gy + gz * gz);
    int v = (int)mag;
    if (v > 500) v = 500;
    _view->set_bar(v);
}
