#pragma once

#include "gfx/canvas.h"

enum {
    BARS_FULL = 15
};

void bars_draw(Canvas *canvas, Color color, int center_x, int baseline, int progress);
