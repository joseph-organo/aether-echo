#include "ui/bars.h"

enum {
    BAR_COUNT = 5,
    BAR_WIDTH = 10,
    BAR_STEP = 18,
    STAGGER = 3
};

static const uint8_t BAR_HEIGHTS[BAR_COUNT] = {22, 42, 58, 36, 48};

void bars_draw(Canvas *canvas, Color color, int center_x, int baseline, int progress)
{
    int left = center_x - (BAR_COUNT * BAR_STEP - (BAR_STEP - BAR_WIDTH)) / 2;
    for (int bar = 0; bar < BAR_COUNT; bar++) {
        int own = progress * 2 - bar * STAGGER;
        own = own < 0 ? 0 : own > BARS_FULL ? BARS_FULL : own;
        int height = BAR_HEIGHTS[bar] * own / BARS_FULL;
        canvas_fill_rect(canvas, (Rect){left + bar * BAR_STEP, baseline - height, BAR_WIDTH, height},
                         color);
    }
}
