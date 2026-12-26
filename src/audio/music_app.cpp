#include "music_app.h"
#include "music_player.h"
#include <LittleFS.h>
#include <WiFi.h>
#include <Arduino.h>

static constexpr int MAX_TRACKS = 64;

struct MusicTrack {
    String source;     // /music/xxx.mp3 或 http://...
    String label;      // "[HTTP] name" / "[本地] name"
    bool   isHttp;
};

static MusicTrack s_tracks[MAX_TRACKS];
static int s_trackCount = 0;
static int s_httpCount = 0;
static int s_localCount = 0;
static int s_currentIndex = -1;
static bool s_autoNext = false;

static lv_obj_t* s_status = nullptr;
static lv_obj_t* s_volume_label = nullptr;
static lv_obj_t* s_volume_slider = nullptr;
static lv_obj_t* g_music_list = nullptr;

static void set_status(const char* text) {
    if (s_status) lv_label_set_text(s_status, text);
}

static void update_volume_label(int percent) {
    if (!s_volume_label) return;
    char b[32];
    snprintf(b, sizeof(b), "音量 %d%%", percent);
    lv_label_set_text(s_volume_label, b);
}

static bool play_index(int idx) {
    if (idx < 0 || idx >= s_trackCount) return false;
    if (!g_music_player.play(s_tracks[idx].source.c_str())) {
        s_currentIndex = -1;
        s_autoNext = false;
        set_status("播放失败（检查WiFi/URL/文件）");
        return false;
    }
    s_currentIndex = idx;
    s_autoNext = true;
    String msg = String("正在播放: ") + s_tracks[idx].label;
    set_status(msg.c_str());
    return true;
}

static void track_btn_cb(lv_event_t* e) {
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;
    int idx = (int)(intptr_t)lv_event_get_user_data(e);
    play_index(idx);
}

static void stop_btn_cb(lv_event_t* e) {
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;
    g_music_player.stop();
    s_autoNext = false;
    s_currentIndex = -1;
    set_status("已停止");
}

static void next_btn_cb(lv_event_t* e) {
    if (lv_event_get_code(e) != LV_EVENT_CLICKED || s_trackCount == 0) return;
    int next = (s_currentIndex < 0) ? 0 : (s_currentIndex + 1) % s_trackCount;
    play_index(next);
}

static void prev_btn_cb(lv_event_t* e) {
    if (lv_event_get_code(e) != LV_EVENT_CLICKED || s_trackCount == 0) return;
    int prev = (s_currentIndex <= 0) ? s_trackCount - 1 : s_currentIndex - 1;
    play_index(prev);
}

static void refresh_btn_cb(lv_event_t* e);

static void volume_slider_cb(lv_event_t* e) {
    if (lv_event_get_code(e) != LV_EVENT_VALUE_CHANGED) return;
    lv_obj_t* s = (lv_obj_t*)lv_event_get_target(e);
    int v = (int)lv_slider_get_value(s);
    g_music_player.setVolume(v / 100.0f);
    update_volume_label(v);
}

static void refresh_tracks() {
    if (!s_status) return;
    s_trackCount = 0;
    s_httpCount = 0;
    s_localCount = 0;
    set_status("扫描列表...");

    lv_obj_t* list = g_music_list;
    if (list) lv_obj_clean(list);

    // 1) HTTP playlist: /music/playlist.txt，每行一个 http:// URL，忽略空行和 # 注释。
    File pf = LittleFS.open("/music/playlist.txt");
    if (pf && !pf.isDirectory()) {
        while (pf.available() && s_trackCount < MAX_TRACKS) {
            String line = pf.readStringUntil('\n');
            line.trim();
            if (line.length() == 0 || line.startsWith("#")) continue;
            if (!line.startsWith("http://") || line.length() > 120) continue;
            String name = line.substring(line.lastIndexOf('/') + 1);
            if (name.length() == 0) name = line;
            MusicTrack t;
            t.source = line;
            t.label = String("[HTTP] ") + name;
            t.isHttp = true;
            s_tracks[s_trackCount++] = t;
            s_httpCount++;
        }
        pf.close();
    }

    // 2) Local MP3: /music/*.mp3（先只读 ASCII 名字；本地小文件）
    File dir = LittleFS.open("/music");
    if (dir && dir.isDirectory()) {
        File f = dir.openNextFile();
        while (f && s_trackCount < MAX_TRACKS) {
            if (!f.isDirectory()) {
                String path = f.path();
                if (path.length() == 0) path = String("/music/") + f.name();
                if (!path.startsWith("/")) path = String("/music/") + path;
                String lower = path;
                lower.toLowerCase();
                if (lower.endsWith(".mp3")) {
                    String name = path.substring(path.lastIndexOf('/') + 1);
                    MusicTrack t;
                    t.source = path;
                    t.label = String("[本地] ") + name;
                    t.isHttp = false;
                    s_tracks[s_trackCount++] = t;
                    s_localCount++;
                }
            }
            f = dir.openNextFile();
        }
        dir.close();
    }

    // 3) 生成列表按钮（和手机音乐 App 一样，点条目播放）。
    for (int i = 0; i < s_trackCount; i++) {
        lv_obj_t* btn = lv_btn_create(list);
        lv_obj_set_size(btn, 306, 38);
        lv_obj_set_style_pad_all(btn, 4, 0);
        lv_obj_t* lab = lv_label_create(btn);
        lv_label_set_text(lab, s_tracks[i].label.c_str());
        lv_obj_set_style_text_color(lab, lv_color_white(), 0);
        lv_obj_center(lab);
        lv_obj_add_event_cb(btn, track_btn_cb, LV_EVENT_CLICKED, (void*)(intptr_t)i);
    }

    if (s_trackCount == 0) {
        set_status("列表为空\n把 MP3 / playlist.txt 放入 data/music 后 uploadfs");
    } else {
        char msg[80];
        snprintf(msg, sizeof(msg), "共 %d 首 (HTTP %d / 本地 %d)",
                 s_trackCount, s_httpCount, s_localCount);
        set_status(msg);
    }
}

lv_obj_t* MusicApp::ensure_screen() {
    if (_screen) return _screen;

    _screen = lv_obj_create(nullptr);
    lv_obj_set_style_bg_color(_screen, lv_color_black(), 0);

    lv_obj_t* title = lv_label_create(_screen);
    lv_label_set_text(title, "音乐");
    lv_obj_set_style_text_color(title, lv_color_white(), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);

    s_status = lv_label_create(_screen);
    lv_label_set_text(s_status, "扫描列表...");
    lv_obj_set_style_text_color(s_status, lv_color_hex(0x69C0FF), 0);
    lv_obj_set_width(s_status, 330);
    lv_obj_set_style_text_align(s_status, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(s_status, LV_ALIGN_TOP_MID, 0, 34);

    g_music_list = lv_obj_create(_screen);
    lv_obj_set_size(g_music_list, 310, 128);
    lv_obj_align(g_music_list, LV_ALIGN_TOP_MID, 0, 74);
    lv_obj_set_style_bg_opa(g_music_list, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(g_music_list, 0, 0);
    lv_obj_set_style_pad_all(g_music_list, 0, 0);
    lv_obj_set_style_pad_row(g_music_list, 5, 0);
    lv_obj_set_flex_flow(g_music_list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_scroll_dir(g_music_list, LV_DIR_VER);
    _list = g_music_list;

    const int by = 210;
    const int bh = 36;
    const int bw = 74;
    lv_obj_t* prev = lv_btn_create(_screen);
    lv_obj_set_size(prev, bw, bh);
    lv_obj_align(prev, LV_ALIGN_TOP_MID, -114, by);
    lv_obj_t* pl = lv_label_create(prev);
    lv_label_set_text(pl, "上一首");
    lv_obj_center(pl);
    lv_obj_add_event_cb(prev, prev_btn_cb, LV_EVENT_CLICKED, nullptr);

    lv_obj_t* stop = lv_btn_create(_screen);
    lv_obj_set_size(stop, bw, bh);
    lv_obj_align(stop, LV_ALIGN_TOP_MID, -38, by);
    lv_obj_t* sl = lv_label_create(stop);
    lv_label_set_text(sl, "停止");
    lv_obj_center(sl);
    lv_obj_add_event_cb(stop, stop_btn_cb, LV_EVENT_CLICKED, nullptr);

    lv_obj_t* next = lv_btn_create(_screen);
    lv_obj_set_size(next, bw, bh);
    lv_obj_align(next, LV_ALIGN_TOP_MID, 38, by);
    lv_obj_t* nl = lv_label_create(next);
    lv_label_set_text(nl, "下一首");
    lv_obj_center(nl);
    lv_obj_add_event_cb(next, next_btn_cb, LV_EVENT_CLICKED, nullptr);

    lv_obj_t* refresh = lv_btn_create(_screen);
    lv_obj_set_size(refresh, bw, bh);
    lv_obj_align(refresh, LV_ALIGN_TOP_MID, 114, by);
    lv_obj_t* rl = lv_label_create(refresh);
    lv_label_set_text(rl, "刷新");
    lv_obj_center(rl);
    lv_obj_add_event_cb(refresh, refresh_btn_cb, LV_EVENT_CLICKED, nullptr);

    s_volume_label = lv_label_create(_screen);
    lv_obj_set_style_text_color(s_volume_label, lv_color_white(), 0);
    lv_obj_align(s_volume_label, LV_ALIGN_TOP_MID, 0, 258);

    s_volume_slider = lv_slider_create(_screen);
    lv_obj_set_size(s_volume_slider, 240, 14);
    lv_obj_align(s_volume_slider, LV_ALIGN_TOP_MID, 0, 286);
    lv_slider_set_range(s_volume_slider, 0, 100);
    int vol = (int)(g_music_player.volume() * 100.0f + 0.5f);
    lv_slider_set_value(s_volume_slider, vol, LV_ANIM_OFF);
    lv_obj_add_event_cb(s_volume_slider, volume_slider_cb, LV_EVENT_VALUE_CHANGED, nullptr);
    update_volume_label(vol);

    return _screen;
}

static void refresh_btn_cb(lv_event_t* e) {
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;
    g_music_player.stop();
    s_autoNext = false;
    s_currentIndex = -1;
    refresh_tracks();
}

void MusicApp::on_enter() {
    // 不停止正在播放的音乐：从桌面/其他应用回到音乐，后台播放继续。
    // 只有第一次进入、或列表为空时才扫描；要重新读 playlist.txt 按“刷新”。
    if (s_trackCount == 0) {
        refresh_tracks();
    }
    if (g_music_player.isPlaying() && s_currentIndex >= 0 && s_currentIndex < s_trackCount) {
        String msg = String("正在播放: ") + s_tracks[s_currentIndex].label;
        set_status(msg.c_str());
    }
    if (s_volume_slider) {
        int vol = (int)(g_music_player.volume() * 100.0f + 0.5f);
        lv_slider_set_value(s_volume_slider, vol, LV_ANIM_OFF);
        update_volume_label(vol);
    }
}

void MusicApp::on_exit() {
    // 保持 HTTP/MP3 解码任务运行：返回桌面后继续播放，歌曲播完由 tick()
    // 自动进入下一首。需要停止用音乐页的“停止”按钮或“刷新”。
    Serial.println("[music] background playback continues");
}

void MusicApp::tick() {
    if (!s_autoNext || s_currentIndex < 0) return;
    if (g_music_player.isPlaying()) return;
    int next = s_currentIndex + 1;
    if (next >= s_trackCount) {
        s_autoNext = false;
        s_currentIndex = -1;
        set_status("播放列表结束");
        return;
    }
    play_index(next);
}

void MusicApp::cancelAutoNext() {
    s_autoNext = false;
    s_currentIndex = -1;
}
