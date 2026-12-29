// STEP 2: all eight wires on. The screen says OK, then shows a counter you turn with the knob.
#include <EnderScreen.h>

EnderScreen screen;
bool ready = false, was_down = false;
int count = 0;

void show() {
    char s[12];
    snprintf(s, sizeof s, " %d ", count);
    screen.text_center(120, 140, 8, col::WHITE, col::BLACK, s);
}

void setup() { Serial.begin(115200); }

void loop() {
    if (!ready) {
        ready = screen.begin();
        Serial.println(ready ? "the screen answered OK" : "no answer: check the wires on screen pins 3, 4, 9 and 10");
        if (!ready) return;
        screen.clear(col::BLACK);
        screen.frame(0, 0, 239, 319, col::ORANGE);
        screen.text_center(120, 40, 4, col::ORANGE, col::BLACK, "HELLO");
        screen.text_center(120, 270, 2, col::GREY, col::BLACK, "turn and press the knob");
        show();
    }
    screen.update();

    int clicks = screen.turned();
    if (clicks) {
        count += clicks;
        if (count > 999) count = 999;
        if (count < -99) count = -99;
        screen.fill(20, 140, 219, 203, col::BLACK);
        show();
    }
    bool d = screen.down();
    if (d && !was_down) screen.beep(1319, 60);
    was_down = d;
}
