// KNOB SKETCH: turn = draw along the lit dial, short press = the other dial, turn while pressed = pen colour,
// hold 1 second = shake it clean.
#include <EnderScreen.h>
#include "sketch.h"

EnderScreen screen;
fun::Sketch toy(screen);
bool ready = false, was_down = false, turned = false, shook = false;
uint32_t down_at = 0;

void setup() { Serial.begin(115200); }

void loop() {
    if (!ready) {
        if (!(ready = screen.begin())) { Serial.println("no answer from the screen"); return; }
        toy.reset();
    }
    screen.update();

    int n = screen.turned();
    bool d = screen.down();
    if (d && !was_down) { down_at = millis(); turned = shook = false; }
    if (d) {
        if (n) { toy.next_colour(n); turned = true; }
        if (!turned && !shook && millis() - down_at >= 1000) { toy.shake(); shook = true; }
    } else {
        if (was_down && !turned && !shook && millis() - down_at > 30) toy.switch_axis();
        toy.turn(n);
    }
    was_down = d;

    if (toy.cue == fun::CUE_TICK) screen.beep(886, 16);
    if (toy.cue == fun::CUE_SHAKE) screen.beep(300, 120);
    toy.cue = fun::CUE_NONE;
}
