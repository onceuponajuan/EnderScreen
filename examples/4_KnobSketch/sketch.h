// KNOB SKETCH, the toy itself.
#pragma once
#include <EnderScreen.h>
#include <EnderScreen.h>

namespace fun {

enum Cue { CUE_NONE, CUE_TICK, CUE_SHAKE };

class Sketch {
  public:
    static const int AX0 = 14, AY0 = 14, AX1 = 225, AY1 = 257, STEP = 3, PEN = 2, COLOURS = 6;

    explicit Sketch(EnderScreen &g) : g(g) {}
    void reset();                 // draws the whole toy, pen in the middle
    void turn(int clicks);        // + = right / up
    void switch_axis();
    void next_colour(int d);
    void shake();                 // wipes the drawing, top to bottom

    Cue cue = CUE_NONE;
    int x = 0, y = 0, colour = 0;
    bool vertical = false;

  private:
    EnderScreen &g;
    void dials();
    void swatch();
    void dot();
};

}
