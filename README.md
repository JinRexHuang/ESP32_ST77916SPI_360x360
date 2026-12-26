# ESP32-S3-WROOM-1-N16R8 驱动 1.8" 圆形 360×360 ST77916 + CST9217 触摸

本项目由原厂 ESP32-C3 例程（`ESP32C3-ST77916SPI_1.8inch Circle_360X360_CST9217-LVGL`）
移植而来，只改了 **引脚配置** 和 **编译目标**，驱动代码 / 初始化序列 / LVGL 配置保持原样。

- 屏幕：W180TE010I-18Z（1.8 英寸圆形 IPS，360×360，ST77916 驱动 IC，CST9217 电容触摸）
- 接口：LCM = 4 线 SPI（4WSPI）；触摸 = I2C（7bit 地址 0x5A）
- 显示：TFT_eSPI 2.5.43（用 `ST7796_DRIVER` 承载原厂 ST77916 初始化序列）
- GUI：LVGL 8.3.11（`lv_demo_widgets`）

---

## 1. 屏幕的 18 pin FPC 定义（资料：《规格书》第 11 页 + 《接口原理参考》）

| FPC 脚 | 信号 | I/O | 说明 |
|---:|---|---|---|
| 1 | TE | O | 防撕裂帧同步输出，不用就悬空 |
| 2 | LEDA | P | 背光 LED 正极，3.1V，需串 5.1Ω 限流 |
| 3 | GND | P | 地 |
| 4 | VCC (VCI) | P | 3.3V |
| 5 | IM0 | I | 接口模式选择，**4 线 SPI 接 GND** |
| 6 | IM2 | I | 接口模式选择，**4 线 SPI 接 3.3V** |
| 7 | SDA3 | I/O | QSPI 数据 3，4 线 SPI 不用 |
| 8 | SDA2 | I/O | QSPI 数据 2，4 线 SPI 不用 |
| 9 | SDA1 | I/O | QSPI 数据 1，4 线 SPI 不用 |
| 10 | SDA0 | I/O | **4 线 SPI 的数据脚（MOSI / SDA / SDI）** |
| 11 | SCK | I | **SPI 时钟（SCL / SCLK）** |
| 12 | RESET | I | **复位，低有效** |
| 13 | CS | I | **片选，低有效** |
| 14 | DC | I | **命令/数据选择：1=数据，0=命令（RS / A0）** |
| 15 | CTP_SCL | I | **触摸 I2C 时钟** |
| 16 | CTP_SDA | I/O | **触摸 I2C 数据** |
| 17 | CTP_RST | I | **触摸复位，低有效** |
| 18 | CTP_INT | I | **触摸中断，低有效** |

> 模式选择（ST77916 手册 6.2 节）：4 线 8bit 串行 = IM2=1、IM1=1、IM0=0。
> 面板只引出 IM0/IM2，IM1 在屏内已固定，所以外部只要把 **IM2 拉高、IM0 拉低**。

---

## 2. 与 ESP32-S3 的接线（本项目的配置）

SCK/MOSI/CS 特意放在 ESP32-S3 的 **FSPI(SPI2) 原生 IO_MUX 引脚** 上，80MHz 下最稳。

### 2.1 显示屏

| 屏幕信号 | FPC 脚 | ESP32-S3 | 备注 |
|---|---:|---|---|
| VCC | 4 | **3V3** | 就近加 100nF + 10µF |
| GND | 3 | **GND** | |
| SCK | 11 | **GPIO12** | FSPICLK |
| SDA0 / MOSI | 10 | **GPIO11** | FSPID |
| CS | 13 | **GPIO10** | FSPICS0 |
| DC | 14 | **GPIO9** | |
| RESET | 12 | **GPIO8** | |
| LEDA / BL | 2 | **GPIO7 → 背光驱动** | 见 2.3 |
| IM2 | 6 | **3V3** | 4 线 SPI 必须为高 |
| IM0 | 5 | **GND** | 4 线 SPI 必须为低 |
| TE | 1 | 不接 | |
| SDA1/2/3 | 9/8/7 | 不接 | 保持悬空即可 |

### 2.2 触摸（CST9217）

| 屏幕信号 | FPC 脚 | ESP32-S3 | 备注 |
|---|---:|---|---|
| CTP_SCL | 15 | **GPIO5** | 4.7k 上拉到 3V3（模块上一般已有） |
| CTP_SDA | 16 | **GPIO4** | 4.7k 上拉到 3V3 |
| CTP_RST | 17 | **GPIO6** | |
| CTP_INT | 18 | **GPIO14** | 下降沿中断 |

### 2.3 背光

LEDA 是 3 颗白光 LED 并联，Vf≈3.1V、总电流约 60mA，**不能直接用 GPIO 驱动**：

- 如果屏带原厂转接板（像 STM32 例程那样只引 8 根线：VCC/GND/SCK/MOSI/DC/CS/RES/**BL**）：
  BL 直接接 **GPIO7**，原厂板是 **高电平点亮**（STM32 例程 `LCD_BLK_Set()` 点亮，已验证）。
- 如果直接焊 18pin FPC，需自己加一路背光驱动：
  - 参考《接口原理参考》用 P-MOS（AO3401）+ 5.1Ω：源极接 3V3，漏极接 LEDA，栅极经 1k 接 **GPIO7**，
    **低电平点亮** → 此时把 `User_Setup.h` 里的 `TFT_BACKLIGHT_ON` 改成 `LOW`。
  - 或用 N-MOS 低边驱动，栅极接 GPIO7，**高电平点亮**。
  - 亮度可给 GPIO7 输出 PWM（`ledcWrite`）。

### 2.4 为什么选这些 GPIO

| 避开 | 原因 |
|---|---|
| GPIO26–GPIO37 | N16R8 的 16MB Flash + 8MB **八线 OPI PSRAM** 占用，绝对不能碰 |
| GPIO19 / GPIO20 | USB D-/D+ |
| GPIO43 / GPIO44 | UART0（串口打印） |
| GPIO0 / 3 / 45 / 46 | strapping 脚，上电电平会影响启动 |
| GPIO48 / GPIO38 | DevKitC-1 板载 RGB LED（不同版本不同脚） |

剩下 4/5/6/7/8/9/10/11/12/13/14 都可放心用，本项目占用其中 11 个。

### 2.5 供电

- 建议用 USB 5V 供电，由开发板 3V3 稳压器供给屏幕。
- 峰值：ESP32-S3 WiFi 发射 ~350mA + 屏逻辑 ~30mA + 背光 ~60mA。
- 屏的 VCC 与 GND 走线尽量短，VCC 对 GND 并 100nF + 10µF，避免花屏/闪屏。

---

## 3. 软件配置（已改好）

| 文件 | 改动 |
|---|---|
| `platformio.ini` | `board = esp32-s3-devkitc-1`；16MB flash + `qio_opi` PSRAM；`default_16MB.csv` 分区；3 个环境：`esp32s3-n16r8` / `-bringup` / `-diag` |
| `lib/TFT_eSPI/User_Setup.h` | `TFT_MOSI 11 / TFT_SCLK 12 / TFT_CS 10 / TFT_DC 9 / TFT_RST 8 / TFT_BL 7`，`TFT_MISO -1`，驱动仍为 `ST7796_DRIVER`，`SPI_FREQUENCY` 默认 80MHz（`-bringup` / `-diag` 环境用 10MHz 便于首次点亮），`TFT_WIDTH/HEIGHT 360`，`TFT_INVERSION_ON`，`TFT_RGB_ORDER TFT_RGB` |
| `lib/TFT_eSPI/TFT_Drivers/ST7796_Init.h` | 已被原厂替换为 **ST77916_W180TE010I 360×360 初始化序列**（这是能点亮的关键） |
| `lib/TFT_eSPI/Processors/TFT_eSPI_ESP32_S3.h` | **修正 TFT_eSPI 2.5.43 在 ESP32-S3 + arduino-esp32 2.0.x 下的致命 bug**：`SPI_PORT` 由 `FSPI`(=0/1) 改为 `2`。否则 `REG_SPI_BASE()` 返回 0，`SPI_USER_REG()` 变成 `0x10`，第一次写 SPI 就 `StoreProhibited (EXCVADDR=0x10)` |
| `lib/lvgl/lv_conf.h` | 原厂配置：16bit 色、48KB 内存、`lv_demo_widgets` 使能 |
| `src/main.cpp` | 触摸脚改为 `SDA=4 SCL=5 RST=6 INT=14`；新增 `BRINGUP_TEST` 点屏测试、`DIAG_MODE` 串口诊断 |

> 两个库都放在工程里的 `lib/` 下（**不再从网上下载**），所以原厂改动不会因为
> 删除 `.pio`、`pio pkg update`、换环境而丢失，也不需要任何补丁脚本。
> 唯一会重新下载的是 `SensorLib`（触摸驱动）。
> 如果哪天把 `lib/TFT_eSPI` 换成了官方版，初始化序列会变回 ST7796 → 不亮/花屏。

---

## 4. 编译与烧录

```powershell
# 0) 不亮/没反应时先跑这个：串口会打印实际编译进去的引脚，并软件模拟 SPI 读屏 ID
pio run -e esp32s3-n16r8-diag -t upload
pio device monitor -b 115200

# 1) 点屏自检（红/绿/蓝/白/黑 + 文字），用来确认接线
pio run -e esp32s3-n16r8-bringup -t upload

# 2) 再跑 LVGL demo
pio run -e esp32s3-n16r8 -t upload

# 串口监视（自带 USB 转串口走 UART0，115200）
pio device monitor -b 115200
```

首次编译会下载 xtensa-esp32s3 工具链（约 200MB）。

---

## 5. 调试顺序 & 常见问题

1. **先只接显示 6 根线**（VCC/GND/SCK/MOSI/CS/DC/RESET）+ 背光，跑 bringup。
   背光先直接给 3V3（串 5.1Ω）确认屏亮，再验证 SPI。
2. 串口应打印 I2C 扫描结果，能看到 `0x5A`（CST9217）。
3. 白色/灰屏：RESET 时序、IM0/IM2 接反、CS/DC 接反、SPI 频率过高。
4. 花屏/闪屏：降 `SPI_FREQUENCY` 到 40MHz；检查电源与地线。
5. 颜色反相（黑变白）：切换 `TFT_INVERSION_ON` / `TFT_INVERSION_OFF`。
6. 红蓝互换：`TFT_RGB_ORDER TFT_BGR`。
7. 图像上下/左右翻转或偏移：`tft.setRotation(0..3)`；本项目屏幕是 360×360 正方形，无需 CGRAM 偏移。
8. 触摸无反应：确认 4.7k 上拉、`CTP_RST` 先拉低 30ms 再拉高、I2C 地址 0x5A；
   `main.cpp` 中 `touch.getModelName()` 会打印型号。
9. 触摸坐标方向不对：用 `touch.setSwapXY()` / `touch.setMirrorXY()` 调整。

---

## 6. 参考资料（同目录《LCD W180TE010I-18Z 调试资料》）

- `1、规格书 W180TE010I-18Z(CTP) SPEC规格书.pdf` — 第 11 页引脚定义、电气参数
- `2、显示屏驱动芯片数据手册 ST77916_SPEC_V1.0_20220830.pdf` — 6.2 节接口模式、8.3.5 节 4 线串行时序
- `3、触摸芯片数据手册 CST9217 V1.0.pdf` — I2C 地址 0xB4/0xB5（7bit 0x5A）
- `4、显示屏初始化代码 ST77916_W180TE010I 360x360 initial code.txt` — 原厂初始化序列
- `6、接口原理参考.pdf` — 18pin FPC 与 SPI/QSPI 两种参考接法、背光电路
