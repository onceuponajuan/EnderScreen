// KNOB BREAKOUT: turn = move the paddle, press = launch the ball (and play again after GAME OVER).
#include <EnderScreen.h>
#include "breakout.h"

EnderScreen screen;
fun::Breakout game(screen);
bool ready = false, was_down = false;
uint32_t next_frame = 0;

const Note START[] = {{587, 70}, {880, 70}, {1319, 70}, {1480, 200}};
const Note LOSE[] = {{240, 120}, {200, 120}, {160, 160}};
const Note CLEAR[] = {{880, 60}, {1319, 60}, {1760, 200}};
const Note OVER[] = {{700, 70}, {500, 70}, {350, 70}, {230, 120}};

void setup() { Serial.begin(115200); }

void loop() {
    if (!ready) {
        if (!(ready = screen.begin())) { Serial.println("no answer from the screen"); return; }
        game.reset();
        screen.play(START, 4);
    }
    screen.update();

    game.turn(screen.turned());
    bool d = screen.down();
    if (!d && was_down) game.press();
    was_down = d;

    if ((int32_t)(millis() - next_frame) >= 0) {
        next_frame = millis() + fun::Breakout::FRAME_MS;
        game.step();
    }
    switch (game.cue) {
        case fun::CUE_PADDLE: screen.beep(523, 18); break;
        case fun::CUE_BRICK: screen.beep(game.cue_hz, 22); break;
        case fun::CUE_LAUNCH: screen.beep(1047, 30); break;
        case fun::CUE_LOSE: screen.play(LOSE, 3); break;
        case fun::CUE_CLEAR: screen.play(CLEAR, 3); break;
        case fun::CUE_OVER: screen.play(OVER, 4); break;
        default: break;
    }
    game.cue = fun::CUE_NONE;
}
