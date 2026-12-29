#include "sketch.h"

namespace fun {

static const uint16_t BODY = col::rgb(200, 25, 25), RIM = col::rgb(130, 10, 10), SCREEN = col::rgb(205, 205, 198);
static const uint16_t INKS[Sketch::COLOURS] = {col::rgb(45, 45, 50), col::rgb(20, 90, 220), col::rgb(20, 150, 60),
                                               col::rgb(150, 40, 200), col::rgb(235, 110, 0), col::rgb(220, 0, 60)};

void Sketch::dials() {
    static const int CX[2] = {44, 196}, CY = 294;
    static const char *LABEL[2] = {"<>", "^v"};
    for (int i = 0; i < 2; i++) {
        bool lit = (i == 1) == vertical;
        g.disc(CX[i], CY, 23, lit ? col::YELLOW : BODY);
        g.disc(CX[i], CY, 19, col::WHITE);
        g.text_center(CX[i], CY - 8, 2, col::BLACK, col::WHITE, LABEL[i]);
    }
}

void Sketch::swatch() {
    g.fill(98, 282, 142, 306, col::WHITE);
    g.fill(101, 285, 139, 303, INKS[colour]);
}

void Sketch::dot() { g.fill(x, y, x + PEN - 1, y + PEN - 1, INKS[colour]); }

void Sketch::reset() {
    vertical = false; colour = 0;
    g.clear(BODY);
    g.fill(AX0 - 4, AY0 - 4, AX1 + 4, AY1 + 4, RIM);
    g.fill(AX0, AY0, AX1, AY1, SCREEN);
    g.text_center(120, 263, 1, col::YELLOW, BODY, "KNOB SKETCH");
    dials();
    swatch();
    x = (AX0 + AX1) / 2; y = (AY0 + AY1) / 2;
    dot();
}

void Sketch::turn(int clicks) {
    if (!clicks) return;
    int nx = x, ny = y;
    if (vertical) ny -= clicks * STEP; else nx += clicks * STEP;
    if (nx < AX0) nx = AX0;
    if (nx > AX1 - PEN + 1) nx = AX1 - PEN + 1;
    if (ny < AY0) ny = AY0;
    if (ny > AY1 - PEN + 1) ny = AY1 - PEN + 1;
    int x0 = nx < x ? nx : x, x1 = nx > x ? nx : x, y0 = ny < y ? ny : y, y1 = ny > y ? ny : y;
    g.fill(x0, y0, x1 + PEN - 1, y1 + PEN - 1, INKS[colour]);   // one box covers the whole straight stroke
    x = nx; y = ny;
}

void Sketch::switch_axis() { vertical = !vertical; dials(); cue = CUE_TICK; }

void Sketch::next_colour(int d) {
    if (!d) return;
    colour = ((colour + d) % COLOURS + COLOURS) % COLOURS;
    swatch();
    dot();
    cue = CUE_TICK;
}

void Sketch::shake() {
    const int bands = 12, h = (AY1 - AY0 + 1 + bands - 1) / bands;
    for (int i = 0; i < bands; i++) {
        int y0 = AY0 + i * h, y1 = y0 + h - 1 > AY1 ? AY1 : y0 + h - 1;
        g.fill(AX0, y0, AX1, y1, col::rgb(170, 170, 160));         // a dark band sweeps down, then the grey comes back
        g.fill(AX0, y0, AX1, y1, SCREEN);
    }
    dot();
    cue = CUE_SHAKE;
}

}
