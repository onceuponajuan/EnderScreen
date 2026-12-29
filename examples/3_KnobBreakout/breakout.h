// KNOB BREAKOUT, the game itself. Only what moves is drawn again (the ball, the paddle's edges, a broken brick),
// so a frame is a few dozen bytes on the wire.
#pragma once
#include <stdint.h>
#include <EnderScreen.h>

namespace fun {

enum Cue { CUE_NONE, CUE_PADDLE, CUE_BRICK, CUE_LOSE, CUE_CLEAR, CUE_LAUNCH, CUE_OVER };

class Breakout {
  public:
    static const int COLS = 8, ROWS = 6, BW = 28, BH = 10, BX0 = 1, BY0 = 44, PITCH_X = 30, PITCH_Y = 14;
    static const int PW = 44, PH = 6, PY = 296, BALL = 6, TOP = 22, STEP = 10, FRAME_MS = 20;

    explicit Breakout(EnderScreen &g) : g(g) {}
    void reset();                 // a new game: the whole screen is drawn
    void turn(int clicks);        // knob clicks, + = right
    void press();                 // launch the ball; after GAME OVER, a new game
    void step();                  // one frame (every FRAME_MS)

    Cue cue = CUE_NONE;           // the sound for the glue to play, then set back to CUE_NONE
    int cue_hz = 0;               // a broken brick's pitch (higher rows sound higher)

    // read-only, for the preview / tests
    int score = 0, lives = 3, level = 1, left = 0;
    bool stuck = true, over = false;
    float bx = 0, by = 0, vx = 0, vy = 0;
    int px = (240 - PW) / 2;

  private:
    EnderScreen &g;
    bool brick[ROWS][COLS] = {};
    float speed = 3.2f;
    bool ball_drawn = false;
    int drawn_x = 0, drawn_y = 0;
    uint32_t seed = 20261128;

    void fill_bricks();
    void draw_bricks();
    void hud(bool all = true);    // all = false: only the score (a brick broke)
    void draw_ball();
    void erase_ball();
    void move_paddle(int old_px);
    void stick();
    bool hit_brick(float x, float y);
    void next_level();
    float rnd();                  // 0 .. 1
};

}
