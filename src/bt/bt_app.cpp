#include "bt_app.h"

lv_obj_t* BtApp::ensure_screen()
{
    if (!_built) {
        _screen = lv_obj_create(nullptr);
        _view.create(_screen);
        _presenter.begin(&_view);
        _built = true;
    }
    return _screen;
}

void BtApp::on_enter()
{
    _presenter.on_enter();
}

void BtApp::on_exit()
{
    // Keep advertising/connection alive when leaving the app, so the phone
    // test can continue in the background.
}
