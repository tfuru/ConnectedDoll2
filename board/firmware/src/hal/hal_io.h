#ifndef HAL_IO_H
#define HAL_IO_H

#include <Adafruit_NeoPixel.h>
#include <Arduino.h>

// GPIOピン定義
#define PIN_TACT_SW 2 // D0
#define PIN_VOLUME 3  // D1
#define PIN_WS2812B 5 // D3

// LEDの数
#define NUM_LEDS 1

class HAL_IO {
public:
  static void init();
  static bool isKeyPressed();
  static bool isLongPressed();
  static bool isButtonHeld();
  static bool isTouchRawActive();
  static void suppressCurrentTouch();
  static void suppressTouchFor(unsigned long durationMs);
  static bool isTouchSuppressed();
  static float readVolume(); // 0.0 ~ 1.0
  static void setLEDColor(uint8_t r, uint8_t g, uint8_t b);
  static void setLEDBrightness(uint8_t brightness);
  static uint8_t getLEDBrightness();
  static void setThemeColor(uint8_t r, uint8_t g, uint8_t b);
  static void getThemeColor(uint8_t &r, uint8_t &g, uint8_t &b);
  static void turnOffLED();
  static void update();

private:
  static Adafruit_NeoPixel pixels;
  static uint8_t currentBrightness;
  static uint8_t themeR;
  static uint8_t themeG;
  static uint8_t themeB;
  static bool lastRawPressed;
  static bool stablePressed;
  static bool ignoreUntilRelease;
  static bool longPressHandled;
  static bool shortPressEvent;
  static bool longPressEvent;
  static bool suppressActive;
  static unsigned long lastRawChangeMs;
  static unsigned long pressStartMs;
  static unsigned long suppressUntilMs;
  static const unsigned long debounceDelay = 40;     // デバウンス閾値 (ms)
  static const unsigned long longPressDelay = 3000;  // 長押し判定時間 (ms)
};

#endif // HAL_IO_H
