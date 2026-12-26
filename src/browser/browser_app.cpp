#include "browser_app.h"

lv_obj_t* BrowserApp::ensure_screen()
{
    if (!_built) {
        _screen = lv_obj_create(nullptr);
        _view.create(_screen);
        _presenter.begin(&_view);
        _built = true;
    }
    return _screen;
}

void BrowserApp::on_enter()
{
    _presenter.on_enter();
}

void BrowserApp::on_exit()
{
    // The HTTP worker task is detached from the screen; a request may finish
    // in the background and its result is kept for the next visit.
}
