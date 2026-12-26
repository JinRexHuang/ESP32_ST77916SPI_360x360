#ifdef SELFTEST
// ---------------------------------------------------------------------------
// ESP32-S3 hardware self-test (env:esp32s3-n16r8-selftest)
//
// 1) toggles GPIO7/8/9/10/11/12 one at a time at 1 Hz, 4 s each
//    -> measure the pin with a multimeter (or LED + 1k to GND).
//       A pin that stays at 0 V or 3.3 V is damaged.
// 2) SPI2 loopback at 1 MHz: jumper GPIO11 (MOSI) to GPIO13 (MISO)
//    -> every byte sent must come back unchanged.
//       PASS: the S3 SPI2 peripheral and GPIO11/12/13 are alive.
//       FAIL: jumper missing, or GPIO11/13/SPI2 damaged.
//
// No TFT_eSPI, no LVGL, no touch. The panel may stay connected
// (CS is held high during the loopback).
// ---------------------------------------------------------------------------
#include <Arduino.h>
#include <SPI.h>
#include <esp_system.h>

static const int   kPins[]  = { 7,  8,  9, 10, 11, 12 };
static const char* kNames[] = { "BL", "RST", "DC", "CS", "MOSI", "SCK" };

void setup()
{
    Serial.begin(115200);
    delay(800);
    Serial.println();
    Serial.println("=== ESP32-S3 hardware self test ===");
    Serial.printf("reset reason : %d\n", (int)esp_reset_reason());
    Serial.printf("chip         : %s rev %d, %d core(s)\n",
                  ESP.getChipModel(), ESP.getChipRevision(), ESP.getChipCores());
    Serial.printf("flash size   : %d KB\n", (int)(ESP.getFlashChipSize() / 1024));
    Serial.printf("free heap    : %d bytes\n", ESP.getFreeHeap());

    Serial.println("\n--- 1) GPIO walk (1 Hz, 4 s per pin) ---");
    for (int i = 0; i < 6; i++) {
        int p = kPins[i];
        pinMode(p, OUTPUT);
        Serial.printf("\n[GPIO%d / %s]\n", p, kNames[i]);
        for (int k = 0; k < 8; k++) {
            digitalWrite(p, (k & 1) ? HIGH : LOW);
            Serial.printf("  GPIO%d = %s\n", p, (k & 1) ? "HIGH" : "LOW");
            delay(500);
        }
        pinMode(p, INPUT);
    }

    Serial.println("\n--- 2) GPIO13 output / pull-up test ---");
    pinMode(13, OUTPUT);
    Serial.println("GPIO13 as output (measure it if you can):");
    for (int k = 0; k < 4; k++) {
        digitalWrite(13, (k & 1) ? HIGH : LOW);
        Serial.printf("  GPIO13 = %s\n", (k & 1) ? "HIGH" : "LOW");
        delay(500);
    }
    pinMode(13, INPUT_PULLUP);
    delay(2);
    int pu = digitalRead(13);
    Serial.printf("GPIO13 with internal pull-up reads %d (expect 1; 0 = shorted low / damaged)\n", pu);

    Serial.println("\nJumper GPIO11 (MOSI) <-> GPIO13 (MISO) now.");
    Serial.println("CS (GPIO10) is held high, so the panel is not addressed.");
    pinMode(10, OUTPUT);
    digitalWrite(10, HIGH);
    delay(5000);

    // Static test: does GPIO13 follow GPIO11 through the jumper?
    pinMode(11, OUTPUT);
    pinMode(13, INPUT);
    digitalWrite(11, LOW);  delay(2); int jlo = digitalRead(13);
    digitalWrite(11, HIGH); delay(2); int jhi = digitalRead(13);
    Serial.printf("Jumper static: GPIO11=LOW -> GPIO13=%d, GPIO11=HIGH -> GPIO13=%d\n", jlo, jhi);
    bool jumperOk = (jlo == 0 && jhi == 1);
    Serial.printf("Jumper static test: %s\n", jumperOk ? "PASS" : "FAIL");

    Serial.println("\n--- 3) SPI2 loopback @ 1 MHz ---");
    SPI.begin(12, 13, 11, -1);           // SCK, MISO, MOSI, SS
    SPI.setFrequency(1000000);

    bool ok = true;
    const uint8_t pat[] = { 0x00, 0xFF, 0x55, 0xAA, 0xA5, 0x5A, 0x01, 0x80 };
    for (uint8_t v : pat) {
        uint8_t r = SPI.transfer(v);
        Serial.printf("  send 0x%02X -> recv 0x%02X   %s\n",
                      v, r, (r == v) ? "OK" : "FAIL");
        if (r != v) ok = false;
    }
    SPI.end();

    Serial.printf("\n[RESULT] jumper=%s  SPI loopback=%s\n",
                  jumperOk ? "PASS" : "FAIL", ok ? "PASS" : "FAIL");
    if (!jumperOk) {
        Serial.println("-> No/wrong jumper, or GPIO13 damaged (see the pull-up line above).");
    } else if (!ok) {
        Serial.println("-> GPIO13 and the jumper are fine, but SPI2 does not read MISO.");
        Serial.println("   Suspect the SPI2 MISO path, not the jumper.");
    } else {
        Serial.println("-> Board is OK (GPIO7..13 + SPI2).");
        Serial.println("   Next: flash -bringup-1m and check the panel wiring.");
    }
    Serial.println("\nSelf test finished. Press RST to run again.");
}

void loop()
{
    static uint32_t last = 0;
    if (millis() - last > 5000) {
        last = millis();
        Serial.println("[selftest] idle, press RST to run again");
    }
    delay(100);
}
#elif defined(MINIMAL_TEST)
// ---------------------------------------------------------------------------
// Bare board test (env:esp32s3-n16r8-min / -min-cdc)
// No PSRAM, no TFT, no LVGL, no touch - only console output + a 1Hz toggle on
// GPIO7 so you can verify the MCU with a multimeter.
//
// The -min-cdc variant enables ARDUINO_USB_CDC_ON_BOOT: then this test prints
// to BOTH the native USB port (Serial) and the CP2102 "UART" port (Serial0),
// so you see output no matter which USB-C socket is plugged in.
// ---------------------------------------------------------------------------
#include <Arduino.h>
#include <esp_system.h>
#include <stdarg.h>

#if ARDUINO_USB_CDC_ON_BOOT
static HardwareSerial &uartOut = Serial0;   // CP2102 / "UART" port (GPIO43/44)
#else
static HardwareSerial &uartOut = Serial;    // Serial already is UART0 here
#endif

static void out(const char *fmt, ...)
{
    char buf[200];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
#if ARDUINO_USB_CDC_ON_BOOT
    Serial.print(buf);       // native USB (USB-CDC)
#endif
    uartOut.print(buf);      // UART0 -> CP2102
}

void setup()
{
#if ARDUINO_USB_CDC_ON_BOOT
    Serial.begin(115200);                          // native USB
    Serial0.begin(115200, SERIAL_8N1, 43, 44);     // UART0
    delay(1500);
#else
    Serial.begin(115200);
    delay(800);                                    // let the USB-UART settle
#endif
    uartOut.println();
    out("=== minimal boot test ===\n");
    out("reset reason : %d\n", (int)esp_reset_reason());
    out("chip         : %s rev %d, %d core(s)\n",
        ESP.getChipModel(), ESP.getChipRevision(), ESP.getChipCores());
    out("cpu freq     : %d MHz\n", getCpuFrequencyMhz());
    out("flash size   : %d KB\n", (int)(ESP.getFlashChipSize() / 1024));
    out("psram size   : %d KB\n", (int)(ESP.getPsramSize() / 1024));
    out("heap free    : %d KB\n", (int)(ESP.getFreeHeap() / 1024));
    out("if you can read this, the MCU + flashing are FINE\n");
    out("GPIO7 now toggles at 1Hz\n");
    pinMode(7, OUTPUT);
}

void loop()
{
    static uint32_t n = 0;
    digitalWrite(7, (n & 1) ? HIGH : LOW);
    out("alive %lu\n", (unsigned long)n);
    n++;
    delay(1000);
}

#else  // ---------------- normal firmware ----------------

#include <lvgl.h>
#include <TFT_eSPI.h>
// #include "demos\lv_demos.h"
// #include <LittleFS.h>
#include <lvgl.h>

#include <Wire.h>
#include "TouchDrvCSTXXX.hpp"
#include "SensorWireHelper.h"

#include "core/app_manager.h"
#include "launcher/launcher_view.h"
#include "wifi/wifi_app.h"
#include "bt/bt_app.h"
#include "browser/browser_app.h"
#include "imu/imu_app.h"
#include "power/power_app.h"
#include "power/power_manager.h"
#include "audio/audio_app.h"
#include "audio/music_app.h"
#include "audio/music_player.h"
#include <LittleFS.h>

// ---------------------------------------------------------------------------
// ESP32-S3-WROOM-1-N16R8 wiring (see README.md)
//   LCD : SCK=12  MOSI/SDA0=11  CS=10  DC=9  RST=8  BL=7   (3V3, GND)
//   TP  : SDA=4   SCL=5         RST=6      INT=14
// ---------------------------------------------------------------------------
#ifndef SENSOR_SDA
#define SENSOR_SDA  4
#endif
#ifndef SENSOR_SCL
#define SENSOR_SCL  5
#endif
#ifndef SENSOR_IRQ
#define SENSOR_IRQ  14
#endif
#ifndef SENSOR_RST
#define SENSOR_RST  6
#endif

TouchDrvCST92xx touch;
int16_t x[5], y[5];
static volatile bool g_touchIrq = false;   // falling edge on CTP_INT; consumed by my_touchpad_read
volatile bool g_suppressClick = false;      // a swipe/drag must not click the tile under its release
static volatile bool g_requestHome = false;   // right-swipe -> go home (loop)

static WifiApp      g_wifi_app;
static BtApp        g_bt_app;
static BrowserApp   g_browser_app;
static ImuApp       g_imu_app;
static PowerOffApp  g_power_app;
static AudioApp     g_audio_app;
static MusicApp     g_music_app;
static LauncherView g_launcher;

/*Change to your screen resolution*/
static const uint16_t screenWidth  = 360;
static const uint16_t screenHeight = 360;

static lv_disp_draw_buf_t draw_buf;
static lv_color_t buf[ screenWidth * screenHeight/4 ];

TFT_eSPI tft = TFT_eSPI(screenWidth, screenHeight); /* TFT instance */

// The backlight is the biggest current consumer on this board. Running it at
// 100 % made the FPC connector hot and sagged 3V3, so every build (normal,
// bring-up, diag) now uses this PWM level instead of the full-on default.
#ifndef BACKLIGHT_LEVEL
#define BACKLIGHT_LEVEL 128
#endif

static void setBacklight(uint8_t level)
{
    ledcSetup(0, 20000, 8);
    ledcAttachPin(TFT_BL, 0);
    ledcWrite(0, level);
}

/* Display flushing */
void my_disp_flush( lv_disp_drv_t *disp_drv, const lv_area_t *area, lv_color_t *color_p )
{
    uint32_t w = ( area->x2 - area->x1 + 1 );
    uint32_t h = ( area->y2 - area->y1 + 1 );

    tft.startWrite();
    tft.setAddrWindow( area->x1, area->y1, w, h );
    tft.pushColors( ( uint16_t * )&color_p->full, w * h, true );
    tft.endWrite();

    lv_disp_flush_ready( disp_drv );
}

/*Read the touchpad*/
/*
void my_touchpad_read( lv_indev_drv_t * indev_drv, lv_indev_data_t * data )
{
    uint16_t touchX, touchY;

    bool touched = tft.getTouch( &touchX, &touchY, 600 );

    if( !touched )
    {
        data->state = LV_INDEV_STATE_REL;
    }
    else
    {
        data->state = LV_INDEV_STATE_PR;

        //Set the coordinates//
        data->point.x = touchX;
        data->point.y = touchY;

        Serial.print( "Data x " );
        Serial.println( touchX );

        Serial.print( "Data y " );
        Serial.println( touchY );
    }
}
*/


// ---------------------------------------------------------------------------
// Touch read.
//
// The CST9217 sits on an I2C bus that has NO external pull-ups on this build
// (only the ~45k internal pull-ups of the ESP32), so read attempts can fail
// with ESP_ERR_TIMEOUT (263) and each failure blocks for tens of ms. LVGL polls
// this callback every ~30ms, so polling blindly made the whole UI stutter and
// lose taps.
//
// Fix: only touch the bus when the controller actually asserts INT (active
// low), and back off for a while after a failed transfer. When nobody is
// touching the panel this costs zero bus time.
// ---------------------------------------------------------------------------
void my_touchpad_read(lv_indev_drv_t *indev_drv, lv_indev_data_t *data)
{
  static bool     intSeenLow   = false;   // learn whether CTP_INT is wired
  static bool     pressed      = false;
  static int16_t  lastX        = 0, lastY = 0;
  static uint32_t lastPointMs  = 0;
  static uint32_t lastPollMs   = 0;
  static bool     swiping      = false;
  static int16_t  swipeX0      = 0, swipeY0 = 0;
  static int16_t  swipeX1      = 0, swipeY1 = 0;
  static uint32_t swipeT0      = 0;

  uint32_t now = millis();
  bool irqFlag = g_touchIrq;
  g_touchIrq = false;
  bool irqLow = (digitalRead(SENSOR_IRQ) == LOW);
  if (irqLow) intSeenLow = true;

  // Idle gate: INT high, no IRQ flag, not pressed, and >120 ms since the last
  // point. Do NOT rely on the INT level alone: a loose/short CTP_INT pulse
  // would otherwise skip every poll, which shows up as "tap does nothing and
  // there is not even a [touch] log".
  //   - the falling-edge interrupt flag forces one poll;
  //   - while idle, still fall back to one poll every 100 ms, so a missed
  //     INT edge cannot hide a touch entirely.
  bool idle = intSeenLow && !irqLow && !irqFlag && !pressed
              && (now - lastPointMs > 120);

  if (idle) {
    if (now - lastPollMs < 100) {
      data->state = LV_INDEV_STATE_REL;
      return;
    }
    // 100 ms elapsed: fall through and do one fallback poll.
  } else if (now - lastPollMs < 15) {
    // Poll at most every 15 ms while active. In between, repeat the previous
    // state so a slow I2C transfer does not look like "finger lifted" to LVGL.
    data->state = pressed ? LV_INDEV_STATE_PR : LV_INDEV_STATE_REL;
    if (pressed) {
      data->point.x = lastX;
      data->point.y = lastY;
    }
    return;
  }
  lastPollMs = now;

  uint32_t t0 = micros();
  bool got = touch.getPoint(x, y, touch.getSupportTouchPoint());
  uint32_t dt = micros() - t0;

  if (got) {
    lastX = x[0];
    lastY = y[0];
    lastPointMs = now;
    pressed = true;

    if (!swiping) {
      swiping  = true;
      swipeX0  = lastX;
      swipeY0  = lastY;
      swipeT0  = now;
      g_suppressClick = false;             // a new touch is a fresh candidate click
      Serial.printf("[touch] down x=%d y=%d\n", lastX, lastY);
    }
    swipeX1 = lastX;
    swipeY1 = lastY;

    data->state   = LV_INDEV_STATE_PR;
    data->point.x = lastX;
    data->point.y = lastY;
  } else if (dt > 12000 && (now - lastPointMs < 120)) {
    // I2C timeout while a touch is in progress: keep the last point instead
    // of reporting a release, otherwise one failed read breaks the drag.
    // A real Wire timeout is ~20 ms (Wire.setTimeOut(20)); a normal 100 kHz
    // read can take several ms. 5 ms was too close to a valid read and made
    // taps/releases unreliable; 12 ms still separates them from a timeout.
    data->state   = LV_INDEV_STATE_PR;
    data->point.x = lastX;
    data->point.y = lastY;
  } else {
    // Fast zero = genuine release.
    if (swiping) {
      int dx = (int)swipeX1 - (int)swipeX0;
      int dy = (int)swipeY1 - (int)swipeY0;
      int adx = abs(dx);
      int ady = abs(dy);
      uint32_t dur = now - swipeT0;
      const char* kind;
      if (adx <= 20 && ady <= 20) {
        kind = (dur <= 700) ? "TAP" : "HOLD";
      } else if (dur <= 800 && adx >= 60 && adx > 2 * ady) {
        kind = (dx > 0) ? "SWIPE_RIGHT" : "SWIPE_LEFT";
      } else if (dur <= 800 && ady >= 60 && ady > 2 * adx) {
        kind = (dy > 0) ? "SWIPE_DOWN" : "SWIPE_UP";
      } else {
        kind = "DRAG";
      }
      Serial.printf("[touch] up x0=%d y0=%d x1=%d y1=%d dx=%d dy=%d dur=%lu ms -> %s\n",
                    swipeX0, swipeY0, swipeX1, swipeY1, dx, dy,
                    (unsigned long)dur, kind);
      // A real horizontal/vertical SWIPE must not turn into a click on the
      // tile that happens to be under the release point (especially after
      // _gesture_cb has already switched back to the launcher). Do not suppress
      // DRAG/HOLD: a slightly-moving finger or a long press may still be a
      // legitimate button click, and over-suppressing makes taps feel dead.
      if (strncmp(kind, "SWIPE_", 6) == 0) g_suppressClick = true;
      // Right swipe on any app screen: go home, independent of LVGL's
      // gesture bubbling (which the list/buttons would otherwise swallow).
      if (dur < 800 && dx > 60 && adx > 2 * ady
          && lv_scr_act() != AppManager::instance().launcher_screen()) {
        g_requestHome = true;
        Serial.printf("[gesture] right swipe dx=%d dy=%d\n", dx, dy);
      }
      swiping = false;
    }
    pressed     = false;
    data->state = LV_INDEV_STATE_REL;
  }
}

// ---------------------------------------------------------------------------
// Hardware diagnostic mode: build env "esp32s3-n16r8-diag" (-DDIAG_MODE).
//
// 1) prints the pin setup that is actually compiled in
// 2) bit-bangs a RDDID (0x04) read over SDA0 at ~250 kHz
//      -> if the panel answers, power + IM0/IM2 + SCK + SDA0 + CS + DC + RST
//         are all correct, and the remaining problem is software
//      -> if it does not answer, it is a wiring / power / IM problem
// 3) if the ID is valid it starts TFT_eSPI and cycles full-screen colours
// ---------------------------------------------------------------------------
#ifdef DIAG_MODE

static void bbDelay() { delayMicroseconds(2); }

static uint8_t bbXfer(uint8_t out, bool rd)
{
    uint8_t in = 0;
    for (int i = 0; i < 8; i++) {
        digitalWrite(TFT_SCLK, LOW);
        bbDelay();
        if (!rd) digitalWrite(TFT_MOSI, (out & 0x80) ? HIGH : LOW);
        out <<= 1;
        bbDelay();
        digitalWrite(TFT_SCLK, HIGH);
        bbDelay();
        in <<= 1;
        if (rd) in |= (digitalRead(TFT_MOSI) ? 1 : 0);
    }
    return in;
}

static void bbBegin()
{
    pinMode(TFT_SCLK, OUTPUT); digitalWrite(TFT_SCLK, LOW);
    pinMode(TFT_MOSI, OUTPUT); digitalWrite(TFT_MOSI, HIGH);
    pinMode(TFT_DC,   OUTPUT); digitalWrite(TFT_DC, HIGH);
    pinMode(TFT_CS,   OUTPUT); digitalWrite(TFT_CS, HIGH);
#ifdef TFT_RST
    if (TFT_RST >= 0) {
        pinMode(TFT_RST, OUTPUT);
        digitalWrite(TFT_RST, LOW);  delay(30);
        digitalWrite(TFT_RST, HIGH); delay(150);
    }
#endif
}

static void bbWriteCmd(uint8_t cmd, const uint8_t *data, int n)
{
    digitalWrite(TFT_CS, LOW);
    digitalWrite(TFT_DC, LOW);
    bbXfer(cmd, false);
    if (data && n > 0) {
        digitalWrite(TFT_DC, HIGH);
        for (int i = 0; i < n; i++) bbXfer(data[i], false);
    }
    digitalWrite(TFT_CS, HIGH);
}

// read n bytes back for a command (4-line serial read: DC=1, panel drives SDA0)
static void bbReadReg(uint8_t cmd, uint8_t *buf, int n)
{
    digitalWrite(TFT_CS, LOW);
    digitalWrite(TFT_DC, LOW);
    bbXfer(cmd, false);
    digitalWrite(TFT_DC, HIGH);
    bbDelay();
    pinMode(TFT_MOSI, INPUT_PULLUP);
    bbDelay();
    for (int i = 0; i < n; i++) buf[i] = bbXfer(0, true);
    pinMode(TFT_MOSI, OUTPUT);
    digitalWrite(TFT_CS, HIGH);
}

static bool anyRealByte(const uint8_t *b, int n)
{
    for (int i = 0; i < n; i++) {
        if (b[i] != 0x00 && b[i] != 0xFF) return true;
    }
    return false;
}

static void bbWake()
{
    uint8_t tmp[4];
    bbWriteCmd(0x01, NULL, 0); delay(50);      // SWRESET
    bbWriteCmd(0x11, NULL, 0); delay(150);     // SLPOUT
    bbReadReg(0x04, tmp, 4);                   // flush one read
}

static void diagDumpPins()
{
    Serial.println();
    Serial.println("=== compiled pin setup (from User_Setup.h) ===");
    Serial.printf("  TFT_MOSI / SDA0 : GPIO%d   (LCD pin 10)\n", TFT_MOSI);
    Serial.printf("  TFT_SCLK        : GPIO%d   (LCD pin 11)\n", TFT_SCLK);
    Serial.printf("  TFT_CS          : GPIO%d   (LCD pin 13)\n", TFT_CS);
    Serial.printf("  TFT_DC          : GPIO%d   (LCD pin 14)\n", TFT_DC);
#ifdef TFT_RST
    Serial.printf("  TFT_RST         : GPIO%d   (LCD pin 12)\n", TFT_RST);
#endif
#ifdef TFT_BL
    Serial.printf("  TFT_BL          : GPIO%d   (backlight %s)\n",
                  TFT_BL, (TFT_BACKLIGHT_ON == HIGH) ? "HIGH=on" : "LOW=on");
#endif
    Serial.printf("  panel size      : %d x %d\n", TFT_WIDTH, TFT_HEIGHT);
    Serial.printf("  SPI clock       : %d Hz\n", SPI_FREQUENCY);
    Serial.println("==============================================");
}

static void diagRun()
{
    diagDumpPins();
    bbBegin();
    bbWake();                       // SWRESET + SLPOUT before reading

    uint8_t id[4] = { 0, 0, 0, 0 };
    uint8_t st[4] = { 0, 0, 0, 0 };
    bool ok = false;
    for (int i = 1; i <= 8; i++) {
        bbReadReg(0x04, id, 4);     // RDDID
        bbReadReg(0x0A, st, 4);     // RDDST
        Serial.printf("[try %d] 04-> %02X %02X %02X %02X   0A-> %02X %02X %02X %02X",
                      i, id[0], id[1], id[2], id[3], st[0], st[1], st[2], st[3]);
        if (anyRealByte(id, 4) || anyRealByte(st, 4)) {
            Serial.println("   <== PANEL ANSWERED");
            ok = true;
            break;
        }
        Serial.println("   <== no answer");
        delay(300);
    }

    if (!ok) {
        Serial.println();
        Serial.println("!!! No answer from the panel. Check, in this order:");
        Serial.println("  1) 3.3V between adapter pin 4 (VCC) and pin 3 (GND)");
        Serial.println("     [backlight on only proves LEDA, NOT that VCC reaches the panel]");
        Serial.println("  2) IM2 = pin 6 -> 3V3, IM0 = pin 5 -> GND (do not swap them)");
        Serial.println("  3) RESET = pin 12 -> GPIO8 (must really toggle)");
        Serial.println("  4) SDA0 pin10->GPIO11, SCK pin11->GPIO12, CS pin13->GPIO10, DC pin14->GPIO9");
        Serial.println("  5) FPC fully inserted, pin 1 (TE) at the correct end");
        Serial.println("  6) all FF = SDA0 never pulled low (open / not connected / wrong IM)");
        Serial.println("     all 00 = SDA0 stuck low (short to GND / panel unpowered or in reset)");
        Serial.println("  7) read-back may simply be unsupported: also try the -bringup env");
        Serial.println();
        for (;;) {
            delay(5000);
            bbReadReg(0x04, id, 4);
            Serial.printf("diag alive, RDDID -> %02X %02X %02X %02X\n",
                          id[0], id[1], id[2], id[3]);
        }
    }

    Serial.println();
    Serial.println("Panel answered -> running TFT_eSPI init + colour cycle");
    tft.begin();
    tft.setRotation(0);
    for (;;) {
        tft.fillScreen(TFT_RED);   Serial.println("fill RED");   delay(1200);
        tft.fillScreen(TFT_GREEN); Serial.println("fill GREEN"); delay(1200);
        tft.fillScreen(TFT_BLUE);  Serial.println("fill BLUE");  delay(1200);
        tft.fillScreen(TFT_WHITE); Serial.println("fill WHITE"); delay(1200);
        tft.fillScreen(TFT_BLACK); Serial.println("fill BLACK"); delay(1200);
    }
}
#endif  // DIAG_MODE

// ---------------------------------------------------------------------------
// Optional hardware bring-up test: build env "esp32s3-n16r8-bringup"
// (-DBRINGUP_TEST) to check wiring without LVGL.
//   ok   -> red / green / blue / white / black full screen + text
//   fail -> white screen, noise, or nothing (see README, section 5)
// ---------------------------------------------------------------------------
#ifdef BRINGUP_TEST
static void bringupTest()
{
    const uint16_t colors[] = { TFT_RED, TFT_GREEN, TFT_BLUE, TFT_WHITE, TFT_BLACK };
    const char*    names[]  = { "RED", "GREEN", "BLUE", "WHITE", "BLACK" };
    for (int i = 0; i < 5; i++) {
        tft.fillScreen(colors[i]);
        tft.setTextColor(i == 3 ? TFT_BLACK : TFT_WHITE, colors[i]);
        tft.setTextDatum(MC_DATUM);
        tft.drawString(names[i], 180, 150, 4);
        tft.drawString("ST77916 360x360", 180, 200, 2);
        delay(1200);
    }
    tft.fillScreen(TFT_BLACK);
    tft.setTextColor(TFT_GREEN, TFT_BLACK);
    for (;;) {
        tft.setTextDatum(TL_DATUM);
        tft.setCursor(20, 20);
        tft.println("bring-up OK");
        tft.println("SCK=12 MOSI=11 CS=10");
        tft.println("DC=9 RST=8 BL=7");
        delay(1000);
    }
}
#endif

void setup()
{
    Serial.begin(115200);
    delay(2000);   // 等串口稳定

    Serial.printf("ESP32-S3 | Flash=%u MB\n", (unsigned)(ESP.getFlashChipSize() / (1024 * 1024)));
    if (psramFound()) {
        Serial.printf("PSRAM OK | total=%u bytes | free=%u bytes\n",
                      (unsigned)ESP.getPsramSize(),
                      (unsigned)ESP.getFreePsram());
        Serial.printf("PSRAM mode: %s\n",
                      ESP.getPsramSize() > 4 * 1024 * 1024 ? "Octal (expected for R8)" : "Quad?");
    } else {
        Serial.println("PSRAM NOT FOUND");
    }
    Serial.begin( 115200 ); /* prepare for possible serial debug */

    String LVGL_Arduino = "Hello Arduino! ";
    LVGL_Arduino += String('V') + lv_version_major() + "." + lv_version_minor() + "." + lv_version_patch();

    Serial.println( LVGL_Arduino );

    // MP3 资源存放在 LittleFS 的 /music；data/music/ 通过 uploadfs 上传。
    if (LittleFS.begin(true)) {
        Serial.println("[fs] LittleFS mounted");
    } else {
        Serial.println("[fs] LittleFS mount failed");
    }

#ifdef DIAG_MODE
    delay(300);
    diagRun();            /* never returns */
#endif

#ifdef BRINGUP_TEST
    tft.begin();          /* also turns the back-light on via TFT_BL */
    tft.setRotation(0);
    setBacklight(BACKLIGHT_LEVEL);   /* do not run the panel at 100 % while testing */
    bringupTest();
#endif
 
    
    #if SENSOR_RST != -1
    pinMode(SENSOR_RST, OUTPUT);
    digitalWrite(SENSOR_RST, LOW);
    delay(30);
    digitalWrite(SENSOR_RST, HIGH);
    delay(50);
    delay(1000);
    #endif
    // 100kHz + short timeout: with only the weak internal pull-ups a stuck bus
    // must not block the LVGL loop for 50ms.
    Wire.begin(SENSOR_SDA, SENSOR_SCL, 100000);
    Wire.setTimeOut(20);

    // INT pin: the panel drives it low while it has a new touch report.
    pinMode(SENSOR_IRQ, INPUT_PULLUP);

     // Scan I2C devices
    SensorWireHelper::dumpDevices(Wire);

    // uint8_t touchAddress = 0x1A;        // Other device addresses are determined by the touch firmware and are generally 0X5A by default.
    uint8_t touchAddress = 0x5A;     // The device address is determined according to the actual situation. Not all device addresses are 0X5A. There can also be other customized device addresses.
     
    // Set to skip register check, used when the touch device address conflicts with other I2C device addresses [0x5A]
    // touch.jumpCheck();
    touch.setPins(SENSOR_RST, SENSOR_IRQ);
    bool result = touch.begin(Wire, touchAddress, SENSOR_SDA, SENSOR_SCL);
    if (result == false) {
        Serial.println("touch is not online..."); //while (1)delay(1000);
    }
    Serial.print("Model :"); Serial.println(touch.getModelName());
     /*
    touch.setCoverScreenCallback([](void *ptr) {
        Serial.print(millis());
        Serial.println(" : The screen is covered");
    }, NULL);
    
    Serial.println("Enter touch sleep mode.");
    // Unable to obtain coordinates after turning on sleep
    // CST9217 Work current ~= 1.3mA
    // CST9217 sleep current = 3.4 uA

  
    touch.sleep();

    int i = 10;
    while (i--) {
        Serial.printf("Wake up after %d seconds\n", i);
        delay(1000);
    } */
   
    // Wakeup touch
    touch.reset();
    // Set touch max xy
    // touch.setMaxCoordinates(240, 296);

    // Set swap xy
    // touch.setSwapXY(true);

    // Set mirror xy
    // touch.setMirrorXY(true, true);

    //Register touch plane interrupt pin
    attachInterrupt(SENSOR_IRQ, []() {
        g_touchIrq = true;
    }, FALLING);
    
    
    lv_init();

    // // 1. 挂载 LittleFS
    // if (!LittleFS.begin(true)) {
    //     Serial.println("LittleFS Mount Failed");
    //     return;
    // }

    // // 2. 为 LVGL 注册文件系统驱动
    // static lv_fs_drv_t fs_drv;
    // lv_fs_drv_init(&fs_drv);
    // fs_drv.letter = 'S';  // 驱动盘符，对应 "S:/..."
    // fs_drv.ready_cb = [](lv_fs_drv_t* drv) -> bool { return true; };
    
    // fs_drv.open_cb = [](lv_fs_drv_t* drv, const char* path, lv_fs_mode_t mode) -> void* {
    //     fs::File* file = new fs::File(LittleFS.open(path, mode == LV_FS_MODE_WR ? "w" : "r"));
    //     if (!(*file)) {
    //         delete file;
    //         return nullptr;
    //     }
    //     return file;
    // };
    
    // // 注意：LVGL 的 close_cb 需要有 lv_fs_res_t 返回值
    // fs_drv.close_cb = [](lv_fs_drv_t* drv, void* file_p) -> lv_fs_res_t { 
    //     delete (fs::File*)file_p; 
    //     return LV_FS_RES_OK; 
    // };
    
    // fs_drv.read_cb = [](lv_fs_drv_t* drv, void* file_p, void* buf, uint32_t btr, uint32_t* br) -> lv_fs_res_t {
    //     *br = ((fs::File*)file_p)->read((uint8_t*)buf, btr);
    //     return LV_FS_RES_OK;
    // };
    
    // fs_drv.seek_cb = [](lv_fs_drv_t* drv, void* file_p, uint32_t pos, lv_fs_whence_t whence) -> lv_fs_res_t {
    //     fs::SeekMode mode = (whence == LV_FS_SEEK_SET) ? fs::SeekSet : (whence == LV_FS_SEEK_CUR) ? fs::SeekCur : fs::SeekEnd;
    //     ((fs::File*)file_p)->seek(pos, mode);
    //     return LV_FS_RES_OK;
    // };
    
    // fs_drv.tell_cb = [](lv_fs_drv_t* drv, void* file_p, uint32_t* pos_p) -> lv_fs_res_t {
    //     *pos_p = ((fs::File*)file_p)->position();
    //     return LV_FS_RES_OK;
    // };
    
    // lv_fs_drv_register(&fs_drv);

    tft.begin();          /* TFT init */
    tft.setRotation( 0 ); /* Landscape orientation, flipped */

    // Same 50 % backlight level as the bring-up builds. Raise BACKLIGHT_LEVEL
    // to 255 only after the LEDA current path has a proper series resistor.
    setBacklight(BACKLIGHT_LEVEL);

    /*Set the touchscreen calibration data,
     the actual data for your display can be acquired using
     the Generic -> Touch_calibrate example from the TFT_eSPI library*/
    //uint16_t calData[5] = { 275, 3620, 264, 3532, 1 };
    //tft.setTouch( calData );

    lv_disp_draw_buf_init( &draw_buf, buf, NULL, screenWidth * screenHeight/4);

    /*Initialize the display*/
    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init( &disp_drv );
    /*Change the following line to your display resolution*/
    disp_drv.hor_res = screenWidth;
    disp_drv.ver_res = screenHeight;
    disp_drv.flush_cb = my_disp_flush;
    disp_drv.draw_buf = &draw_buf;
    lv_disp_drv_register( &disp_drv );

    /*Initialize the (dummy) input device driver*/
    static lv_indev_drv_t indev_drv;
    lv_indev_drv_init( &indev_drv );
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = my_touchpad_read;
    lv_indev_drv_register( &indev_drv );
  
    /* Create simple label */
    // lv_obj_t *label = lv_label_create( lv_scr_act() );
    // lv_label_set_text( label, "Hello Ardino and LVGL!");
    // lv_obj_align( label, LV_ALIGN_CENTER, 0, 0 );
 
    /* Try an example. See all the examples 
     * online: https://docs.lvgl.io/master/examples.html
     * source codes: https://github.com/lvgl/lvgl/tree/e7f88efa5853128bf871dde335c0ca8da9eb7731/examples */
     //lv_example_btn_1();
   
     /*Or try out a demo. Don't forget to enable the demos in lv_conf.h. E.g. LV_USE_DEMOS_WIDGETS*/
    //   lv_demo_widgets();               
     //lv_demo_benchmark();          
     //lv_demo_keypad_encoder();     
     //lv_demo_music();              
     //lv_demo_printer();
    // lv_demo_stress();

    // ---- 桌面 + 应用管理 ----
    lv_obj_t* launcher_scr = lv_obj_create(nullptr);
    g_launcher.create(launcher_scr);

    AppManager& mgr = AppManager::instance();
    mgr.set_launcher(launcher_scr);
    mgr.add_app(&g_wifi_app);
    mgr.add_app(&g_bt_app);
    mgr.add_app(&g_browser_app);
    mgr.add_app(&g_imu_app);
    mgr.add_app(&g_power_app);
    mgr.add_app(&g_audio_app);
    mgr.add_app(&g_music_app);

    g_launcher.rebuild();            // 按注册表画图标
    mgr.go_home(false);              // 默认显示桌面

    Serial.println( "Setup done" );
}

void loop()
{
    lv_timer_handler(); /* let the GUI do its work */

    // Right swipe detected in the touch callback: switch screen outside the
    // indev/timer context, then let LVGL redraw on its own.
    if (g_requestHome) {
        g_requestHome = false;
        AppManager::instance().go_home(true);
    }

    // 音乐应用：一首播放结束后自动切到列表中的下一首。
    g_music_app.tick();
    // 桌面顶部居中后台音乐图标：音乐播放中显示，停止后恢复“应用”标题。
    g_launcher.set_music_playing(g_music_player.isPlaying());

    // 关机应用：先关背光、让屏进入 sleep，再让 WiFi/BLE 停止并进入 deep sleep。
    if (PowerManager::takeRequest()) {
        Serial.println("[power] shutdown requested -> display off, deep sleep");
        setBacklight(0);
        tft.writecommand(0x10);          // ST77916 sleep in
        PowerManager::enterDeepSleep();  // never returns
    }

    delay( 5 );
    // 每 5 秒打印一次剩余内存
    static uint32_t last = 0;
    if (millis() - last > 5000) {
        Serial.printf("Free Heap: %d bytes\n", ESP.getFreeHeap());
        last = millis();
    }
}

#endif  // !MINIMAL_TEST
