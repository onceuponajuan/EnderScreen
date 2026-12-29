#include "EnderScreen.h"
#include <math.h>
#include <string.h>

static const uint8_t TAIL[4] = {0xCC, 0x33, 0xC3, 0x3C};      // every message ends with these four bytes
static const uint8_t CHAR_W[9] = {8, 6, 8, 12, 16, 20, 24, 28, 32};

static int limit(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

// ---------------------------------------------------------------- the knob: two contacts that close to ground in turn
static volatile uint8_t q[64];
static volatile uint8_t q_head = 0;
static uint8_t q_tail = 0;
static void IRAM_ATTR knob_changed() {
    q[q_head & 63] = (digitalRead(PIN_KNOB_7) ? 2 : 0) | (digitalRead(PIN_KNOB_8) ? 1 : 0);
    q_head = q_head + 1;
}

int EnderScreen::turned() {
    static const int8_t dir[16] = {0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};
    static int last = 3, acc = 0;
    int clicks = 0;
    while (q_tail != q_head) {
        int now = q[q_tail & 63];
        q_tail++;
        acc += dir[(last << 2) | now];
        last = now;
        if (now != 3) continue;                                // a click ends with both contacts open
        if (acc >= 2) clicks++;
        if (acc <= -2) clicks--;
        acc = 0;
    }
    return clicks;
}

bool EnderScreen::down() { return digitalRead(PIN_PRESS) == LOW; }

// ---------------------------------------------------------------- serial to the screen
bool EnderScreen::begin() {
    if (!started) {
        started = true;
        Serial1.begin(115200, SERIAL_8N1, PIN_RX, PIN_TX);
        pinMode(PIN_KNOB_7, INPUT_PULLUP);
        pinMode(PIN_KNOB_8, INPUT_PULLUP);
        pinMode(PIN_PRESS, INPUT_PULLUP);
        attachInterrupt(digitalPinToInterrupt(PIN_KNOB_7), knob_changed, CHANGE);
        attachInterrupt(digitalPinToInterrupt(PIN_KNOB_8), knob_changed, CHANGE);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
        ledcAttach(PIN_BEEP, 2000, 10);
#else
        ledcSetup(2, 2000, 10);
        ledcAttachPin(PIN_BEEP, 2);
#endif
        tone_out(0);
        delay(800);                                            // the screen's own start-up
    }
    if (!hello(400)) { delay(600); return false; }
    ink_now = paper_now = 1;
    brightness(64);
    return true;
}

// AA 00 CC 33 C3 3C. The screen answers AA 00 'O' 'K' ... CC 33 C3 3C, and only when it has nothing left to draw.
bool EnderScreen::hello(uint32_t wait_ms) {
    while (Serial1.available()) Serial1.read();
    static const uint8_t ask[6] = {0xAA, 0x00, 0xCC, 0x33, 0xC3, 0x3C};
    Serial1.write(ask, 6);
    static const uint8_t ok[4] = {0xAA, 0x00, 'O', 'K'};
    int got_ok = 0, got_tail = 0;
    uint32_t t = millis();
    while (millis() - t < wait_ms) {
        update();
        if (!Serial1.available()) continue;
        uint8_t c = Serial1.read();
        if (got_ok < 4) got_ok = c == ok[got_ok] ? got_ok + 1 : c == ok[0] ? 1 : 0;
        else {
            got_tail = c == TAIL[got_tail] ? got_tail + 1 : c == TAIL[0] ? 1 : 0;
            if (got_tail == 4) return true;
        }
    }
    return false;
}

void EnderScreen::settle() {
    if (unsynced) hello(400);
    unsynced = 0;
}

void EnderScreen::end() {
    memcpy(buf + n, TAIL, 4);
    uint32_t t = millis();
    while (tune && millis() - t < 2000) { update(); delay(1); }    // never draw while it beeps
    Serial1.write(buf, n + 4);
    unsynced += n + 4;
    if (unsynced >= 256) settle();
}

// ---------------------------------------------------------------- the commands
void EnderScreen::colours(uint16_t ink, uint16_t paper) {          // 0x40
    if (ink == ink_now && paper == paper_now) return;
    start(0x40); word(ink); word(paper); end();
    ink_now = ink; paper_now = paper;
}

void EnderScreen::clear(uint16_t c) { colours(col::WHITE, c); start(0x52); end(); }

void EnderScreen::box(uint8_t cmd, int x0, int y0, int x1, int y1) {
    start(cmd);
    word(limit(x0, 0, W - 1)); word(limit(y0, 0, H - 1));
    word(limit(x1, 0, W - 1)); word(limit(y1, 0, H - 1));
    end();
}

void EnderScreen::fill(int x0, int y0, int x1, int y1, uint16_t c) {
    if (x1 < x0) { int t = x0; x0 = x1; x1 = t; }
    if (y1 < y0) { int t = y0; y0 = y1; y1 = t; }
    if (x1 < 0 || y1 < 0 || x0 >= W || y0 >= H) return;
    colours(c, paper_now == 1 ? 0 : paper_now);
    box(0x5B, x0, y0, x1, y1);
}

void EnderScreen::frame(int x0, int y0, int x1, int y1, uint16_t c) {
    colours(c, paper_now == 1 ? 0 : paper_now);
    box(0x59, x0, y0, x1, y1);
}

void EnderScreen::line(int x0, int y0, int x1, int y1, uint16_t c) {
    colours(c, paper_now == 1 ? 0 : paper_now);
    box(0x51, x0, y0, x1, y1);
}

void EnderScreen::invert(int x0, int y0, int x1, int y1) { box(0x5C, x0, y0, x1, y1); }

void EnderScreen::disc(int cx, int cy, int r, uint16_t c) {        // no circle command: one filled box per row
    for (int dy = -r; dy <= r; dy++) {
        int w = (int)lround(sqrt((double)r * r - (double)dy * dy));
        fill(cx - w, cy + dy, cx + w, cy + dy, c);
    }
}

void EnderScreen::text(int x, int y, int size, uint16_t ink, uint16_t paper, const char *s) {   // 0x98
    start(0x98); word(limit(x, 0, W - 1)); word(limit(y, 0, H - 1));
    byte(0x00); byte(0x42);                                        // built-in letters, paper painted behind them
    byte(limit(size, 0, 8)); word(ink); word(paper);
    while (*s) byte((uint8_t)*s++);
    end();
    ink_now = paper_now = 1;                                       // send the colours again after a text
}

void EnderScreen::text_center(int cx, int y, int size, uint16_t ink, uint16_t paper, const char *s) {
    text(cx - (int)strlen(s) * CHAR_W[limit(size, 0, 8)] / 2, y, size, ink, paper, s);
}

void EnderScreen::brightness(int level) { start(0x5F); byte(limit(level, 0, 64)); end(); }

// ---------------------------------------------------------------- the beeper
void EnderScreen::tone_out(int hz) {
    int duty = hz ? limit(volume, 0, 50) * 1023 / 100 : 0;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    if (duty) ledcChangeFrequency(PIN_BEEP, hz, 10);
    ledcWrite(PIN_BEEP, duty);
#else
    if (duty) ledcChangeFrequency(2, hz, 10);
    ledcWrite(2, duty);
#endif
}

void EnderScreen::play(const Note *notes, int count) {
    if (volume <= 0) return;
    settle();                                                      // the screen finishes first
    tune = notes; tune_n = count; tune_i = 0; tune_next = millis();
    update();
}

void EnderScreen::beep(int hz, int ms) { one.hz = hz; one.ms = ms; play(&one, 1); }

void EnderScreen::update() {
    if (!tune || (int32_t)(millis() - tune_next) < 0) return;
    if (tune_i >= tune_n) { tone_out(0); tune = nullptr; return; }
    tone_out(tune[tune_i].hz);
    tune_next = millis() + tune[tune_i].ms;
    tune_i++;
}
