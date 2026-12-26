#pragma once
#include <Arduino.h>
#include <functional>

// 前向声明 lv_obj_t，避免整个 LVGL 头文件被拉进所有包含者
struct _lv_obj_t;
typedef struct _lv_obj_t lv_obj_t;

class WifiView {
public:
    using EventCb = std::function<void()>;

    void create(lv_obj_t* parent);               // 构建圆形屏布局
    void on_scan_clicked(EventCb cb);            // 注册“扫描按钮”回调
    void on_switch_changed(EventCb cb);          // 注册“开关变化”回调

    void set_status_text(const char* txt);
    void clear_list();
    void add_network(const char* ssid, int rssi, bool encrypted);
    bool is_switch_on() const;

    using ConnectCb = std::function<void(const char* ssid, const char* pwd)>;
    using ItemClickCb = std::function<void(const char* ssid, bool is_encrypted)>;

    // 注册回调
    void on_item_clicked(ItemClickCb cb) { _item_cb = cb; }
    void on_connect_confirm(ConnectCb cb) { _connect_cb = cb; }

    // 弹窗控制
    void show_password_popup(const char* ssid);
    void hide_password_popup();

private:
    // LVGL 对象指针用 void* 藏起来，头文件里不暴露 lvgl.h
    void* _list   = nullptr;
    void* _status = nullptr;
    void* _switch = nullptr;
    EventCb _scan_cb;
    EventCb _switch_cb;
    
    ItemClickCb _item_cb;
    ConnectCb   _connect_cb;

    void* _popup      = nullptr;
    void* _textarea   = nullptr;
    void* _kb         = nullptr;
    char  _selected_ssid[33] = {0};
};