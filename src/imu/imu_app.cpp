#include "imu_app.h"

lv_obj_t* ImuApp::ensure_screen()
{
    if (!_built) {
        _screen = lv_obj_create(nullptr);
        _view.create(_screen);
        _presenter.begin(&_view);
        _built = true;
    }
    return _screen;
}

void ImuApp::on_enter()
{
    _presenter.on_enter();
}

void ImuApp::on_exit()
{
    // Stop polling the shared I2C bus while another app is on screen.
    _presenter.on_exit();
}
