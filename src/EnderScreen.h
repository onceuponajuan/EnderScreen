// EnderScreen - drive the stock Ender 3 V3 SE screen (picture, knob, press, beeper) from an ESP32 DevKit (WROOM-32).
// The display is a TJC3224T132: 240 x 320, upright. You send it short commands over serial (115200), never pixels.
// The commands were worked out by jpcurti: https://github.com/jpcurti/E3V3SE_display_klipper (docs/). The code here is our own.
//
// Two things this library does for you, both found the hard way on a real screen:
//   1. The screen never says "slow down". Send too much and it drops commands (stray boxes). But it answers a hello only
//      once everything sent before it is drawn, so every 256 bytes we send a hello and wait for the answer.
//   2. Nothing is drawn while the beeper sounds. Drawing and beeping together gave stray boxes on our bench.
#pragma once
#include <Arduino.h>

// The eight wires. Screen pin -> ESP32. Pins 1 and 2 of the plug stay empty.
#ifndef ENDER_PINS
#define ENDER_PINS
const int PIN_RX = 27;               // screen pin 3, the screen's TX
const int PIN_TX = 26;               // screen pin 4, the screen's RX
const int PIN_PRESS = 25;            // screen pin 5
const int PIN_BEEP = 4;              // screen pin 6
const int PIN_KNOB_7 = 33;           // screen pin 7
const int PIN_KNOB_8 = 32;           // screen pin 8
#endif                               // screen pin 9 -> GND, screen pin 10 -> VIN (5 V)

namespace col {                      // the screen's colours are 16 bit: 5 red, 6 green, 5 blue
constexpr uint16_t rgb(int r, int g, int b) { return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)); }
const uint16_t BLACK = 0x0000, WHITE = 0xFFFF, GREY = 0x8410, PAPER = 0x0841, CYAN = 0x07FF, ORANGE = 0xFC60,
               RED = 0xF800, GREEN = 0x07E0, BLUE = 0x001F, YELLOW = 0xFFE0;
}

struct Note { uint16_t hz, ms; };    // hz 0 = a rest

class EnderScreen {
  public:
    static const int W = 240, H = 320;

    bool begin();                    // call in loop() until it returns true: the screen has answered OK
    void update();                   // call every loop(): keeps the beeper's notes moving

    // drawing. Text sizes: 0 = 8x8, 1 = 6x12, 2 = 8x16, 3 = 12x24, 4 = 16x32, 5 = 20x40, 6 = 24x48, 7 = 28x56, 8 = 32x64
    void clear(uint16_t c);
    void fill(int x0, int y0, int x1, int y1, uint16_t c);
    void frame(int x0, int y0, int x1, int y1, uint16_t c);
    void line(int x0, int y0, int x1, int y1, uint16_t c);
    void invert(int x0, int y0, int x1, int y1);
    void disc(int cx, int cy, int r, uint16_t c);
    void text(int x, int y, int size, uint16_t ink, uint16_t paper, const char *s);
    void text_center(int cx, int y, int size, uint16_t ink, uint16_t paper, const char *s);
    void brightness(int level);      // 0 .. 64
    void settle();                   // waits until the screen has drawn everything sent so far

    // the knob
    int turned();                    // clicks since the last call, + = right
    bool down();                     // is it pressed right now

    // the beeper. It plays while your program goes on; a drawing command waits for it to finish
    void beep(int hz, int ms);
    void play(const Note *notes, int count);
    int volume = 6;                  // 0 (off) .. 50: the pulse width in %

  private:
    uint8_t buf[96];
    int n = 0, unsynced = 0;
    bool started = false;
    uint16_t ink_now = 1, paper_now = 1;
    Note one = {0, 0};
    const Note *tune = nullptr;
    int tune_n = 0, tune_i = 0;
    uint32_t tune_next = 0;
    void start(uint8_t cmd) { n = 0; buf[n++] = 0xAA; buf[n++] = cmd; }
    void byte(uint8_t v) { if (n < (int)sizeof buf - 4) buf[n++] = v; }
    void word(uint16_t v) { byte(v >> 8); byte(v & 0xFF); }
    void box(uint8_t cmd, int x0, int y0, int x1, int y1);
    void colours(uint16_t ink, uint16_t paper);
    void end();
    bool hello(uint32_t wait_ms);
    void tone_out(int hz);
};
