#include "breakout.h"
#include <math.h>
#include <stdio.h>

namespace fun {

static const uint16_t PAPER = col::PAPER, BALL_C = col::WHITE, PAD_C = col::CYAN;
static const uint16_t ROW_C[Breakout::ROWS] = {col::rgb(255, 70, 70), col::rgb(255, 150, 40), col::rgb(255, 220, 40),
                                               col::rgb(80, 220, 90), col::rgb(60, 170, 255), col::rgb(170, 110, 255)};

float Breakout::rnd() { seed = seed * 1664525u + 1013904223u; return (seed >> 8) / 16777216.0f; }

void Breakout::fill_bricks() {
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++) brick[r][c] = true;
    left = ROWS * COLS;
}

void Breakout::draw_bricks() {
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
            if (brick[r][c]) {
                int x = BX0 + c * PITCH_X, y = BY0 + r * PITCH_Y;
                g.fill(x, y, x + BW - 1, y + BH - 1, ROW_C[r]);
            }
}

void Breakout::hud(bool all) {
    char s[24];
    snprintf(s, sizeof s, "SCORE %d", score);           // the score only grows, so its own background covers the old one
    g.text(4, 2, 2, col::WHITE, PAPER, s);
    if (!all) return;
    snprintf(s, sizeof s, "LV %d", level);
    g.text_center(132, 2, 2, col::YELLOW, PAPER, s);
    snprintf(s, sizeof s, "BALLS %d", lives);
    g.text(EnderScreen::W - 4 - 8 * 7, 2, 2, col::WHITE, PAPER, s);
}

void Breakout::erase_ball() {
    if (!ball_drawn) return;
    g.fill(drawn_x, drawn_y, drawn_x + BALL - 1, drawn_y + BALL - 1, PAPER);
    ball_drawn = false;
    if (drawn_y + BALL > PY && drawn_x + BALL > px && drawn_x < px + PW)    // a missed ball fell past the paddle's top: mend it
        g.fill(drawn_x > px ? drawn_x : px, PY, (drawn_x + BALL < px + PW ? drawn_x + BALL : px + PW) - 1,
               drawn_y + BALL - 1 < PY + PH - 1 ? drawn_y + BALL - 1 : PY + PH - 1, PAD_C);
}

void Breakout::draw_ball() {
    int x = (int)lroundf(bx), y = (int)lroundf(by);
    if (ball_drawn && x == drawn_x && y == drawn_y) return;
    erase_ball();
    g.fill(x, y, x + BALL - 1, y + BALL - 1, BALL_C);
    ball_drawn = true; drawn_x = x; drawn_y = y;
}

// only the strips that changed: the side the paddle left is wiped, the side it entered is painted
void Breakout::move_paddle(int old) {
    if (px == old) return;
    int y1 = PY + PH - 1;
    if (px > old) {
        g.fill(old, PY, (px < old + PW ? px : old + PW) - 1, y1, PAPER);
        g.fill(px > old + PW ? px : old + PW, PY, px + PW - 1, y1, PAD_C);
    } else {
        g.fill(px + PW > old ? px + PW : old, PY, old + PW - 1, y1, PAPER);
        g.fill(px, PY, (old < px + PW ? old : px + PW) - 1, y1, PAD_C);
    }
}

void Breakout::stick() {                 // the ball waits on the paddle for a press
    stuck = true;
    g.fill(px, PY, px + PW - 1, PY + PH - 1, PAD_C);   // whole again, whatever the last ball did to it
    bx = px + PW / 2 - BALL / 2;
    by = PY - BALL;
    draw_ball();
    g.text_center(120, 200, 2, col::YELLOW, PAPER, "PRESS TO LAUNCH");
}

void Breakout::reset() {
    score = 0; lives = 3; level = 1; over = false; speed = 3.2f; px = (240 - PW) / 2;
    fill_bricks();
    g.clear(PAPER);
    ball_drawn = false;
    hud();
    g.line(0, TOP - 2, EnderScreen::W - 1, TOP - 2, col::GREY);
    draw_bricks();
    stick();
}

void Breakout::turn(int clicks) {
    if (over || !clicks) return;
    int old = px;
    px += clicks * STEP;
    if (px < 0) px = 0;
    if (px > EnderScreen::W - PW) px = EnderScreen::W - PW;
    move_paddle(old);
    if (stuck) { bx = px + PW / 2 - BALL / 2; draw_ball(); }
}

void Breakout::press() {
    if (over) { reset(); cue = CUE_LAUNCH; return; }
    if (!stuck) return;
    stuck = false;
    g.fill(0, 200, EnderScreen::W - 1, 215, PAPER);              // the PRESS TO LAUNCH line
    float a = (rnd() - 0.5f) * 1.2f;                     // up to ~34 degrees either side of straight up
    vx = speed * sinf(a);
    vy = -speed * cosf(a);
    cue = CUE_LAUNCH;
}

bool Breakout::hit_brick(float x, float y) {          // breaks every brick the ball would overlap at (x, y)
    bool hit = false;
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++) {
            if (!brick[r][c]) continue;
            int x0 = BX0 + c * PITCH_X, y0 = BY0 + r * PITCH_Y;
            if (x + BALL <= x0 || x >= x0 + BW || y + BALL <= y0 || y >= y0 + BH) continue;
            brick[r][c] = false;
            left--;
            score += 10 * (ROWS - r);
            g.fill(x0, y0, x0 + BW - 1, y0 + BH - 1, PAPER);
            cue = CUE_BRICK;
            cue_hz = 660 + (ROWS - 1 - r) * 140;
            hit = true;
        }
    if (hit) hud(false);
    return hit;
}

void Breakout::next_level() {
    level++;
    speed = speed * 1.12f > 7.0f ? 7.0f : speed * 1.12f;
    erase_ball();
    fill_bricks();
    draw_bricks();
    hud();
    stick();
    cue = CUE_CLEAR;
}

void Breakout::step() {
    if (over || stuck) return;
    float nx = bx + vx;                                  // across first, then down: each can bounce on its own
    if (nx < 0) { nx = -nx; vx = -vx; }
    if (nx > EnderScreen::W - BALL) { nx = 2 * (EnderScreen::W - BALL) - nx; vx = -vx; }
    if (hit_brick(nx, by)) { vx = -vx; nx = bx; }
    bx = nx;

    float ny = by + vy;
    if (ny < TOP) { ny = 2 * TOP - ny; vy = -vy; }
    if (hit_brick(bx, ny)) { vy = -vy; ny = by; }
    if (vy > 0 && by + BALL <= PY && ny + BALL > PY && bx + BALL > px && bx < px + PW) {
        float off = ((bx + BALL / 2.0f) - (px + PW / 2.0f)) / (PW / 2.0f);   // -1 left edge .. +1 right edge
        if (off < -1) off = -1;
        if (off > 1) off = 1;
        float a = off * 1.0f;                            // the edges send it off at ~57 degrees
        vx = speed * sinf(a);
        vy = -speed * cosf(a);
        ny = PY - BALL;
        cue = CUE_PADDLE;
    }
    by = ny;

    if (left == 0) { next_level(); return; }
    if (by >= EnderScreen::H - BALL) {                           // missed
        erase_ball();
        lives--;
        hud();
        if (lives <= 0) {
            over = true;
            g.text_center(120, 170, 4, col::RED, PAPER, "GAME OVER");
            g.text_center(120, 215, 2, col::WHITE, PAPER, "press to play again");
            cue = CUE_OVER;
        } else {
            cue = CUE_LOSE;
            stick();
        }
        return;
    }
    draw_ball();
}

}
