把要播放的 MP3 文件复制到本目录（data/music/），然后执行：

    pio run -e esp32s3-n16r8 -t uploadfs --upload-port COM13

（注意：uploadfs 会替换整个 LittleFS 文件系统。当前分区表给文件系统约 7.94MB，
所以 MP3 总大小不要超过约 7.5MB；更大的文件需要改 partitions.csv 或用 SD/HTTP 流。）

上传后，打开桌面“音乐”应用，应用会扫描 LittleFS 的 /music 目录，
列出所有 .mp3 文件，点击文件名播放，点“停止”停止。

文件名只能用英文/数字/下划线/短横线（例如 song.mp3）：
mklittlefs 在 Windows 上打不开这个目录里的中文/GBK 文件名，会报
“unable to open '/music/...mp3' / error adding file!”；
中文文件名在 LVGL 的字体里也会显示空白。

支持 ID3/普通 MP3；解码由 ESP8266Audio 1.9.7 完成，输出到 MAX98357。
音乐应用底部有“音量”滑条，默认 20%，拖动即可实时调整 MP3 音量。

--- HTTP 流（大文件推荐，不占 LittleFS）---

1. 手机/电脑与 ESP32 连到同一个 WiFi/热点（先用桌面 WiFi 应用连上）。
2. 手机/电脑运行一个 HTTP 文件服务器，目录里放 MP3。例如：
   - PC: 在放 song.mp3 的目录执行 python -m http.server 8000
   - Android Termux: cd 到目录；python -m http.server 8000
   - 手机热点时服务器 IP 通常是 192.168.43.1；PC 热点通常是 192.168.137.1；
     以服务器实际 IP 为准；Windows 防火墙要允许 Python/端口 8000。
3. 编辑本目录的 playlist.txt：每行一个 HTTP 地址，例如：
   http://192.168.137.1:8000/song1.mp3
   http://192.168.137.1:8000/song2.mp3
   空行和 # 开头的注释行会被忽略。改完执行 uploadfs 上传 playlist.txt
   （只改列表也要重新 uploadfs；要先把会报错的大 MP3 从 data/music 移走）。
   注意：大 MP3（例如 43.64MB 的中文名歌曲）不要留在 data/music/，请放到
   手机/PC 的 HTTP 服务器目录，否则 uploadfs 仍会因为文件过大/中文名失败。
4. 打开桌面“音乐”应用，列表会把 HTTP 条目显示为 [HTTP] 文件名，本地
   小文件显示为 [本地] 文件名，点条目播放；支持上一首/下一首/刷新，
   一首播完自动播下一首；底部音量滑条实时调整。串口会显示
   [mp3] play http://... / [mp3] decoder begin=1。
5. 只支持 http://，URL 不超过 120 字符；https:// 不行。长时间播放/解码需要内存，
   如果重启或卡顿，换低码率 MP3（128kbps 或更低）或先关闭蓝牙/浏览器。
