#include "check.h"
#include "ui/bars.h"

enum {
    WIDTH = 120,
    HEIGHT = 80,
    CENTER = 60,
    BASELINE = 70,
    LEFT = CENTER - 41,
    STEP = 18,
    COLOR = 0xFFFF
};

static Color pixels[WIDTH * HEIGHT];

static Canvas drawn(int progress)
{
    Canvas canvas = canvas_make(pixels, (Rect){0, 0, WIDTH, HEIGHT});
    canvas_clear(&canvas, 0);
    bars_draw(&canvas, COLOR, CENTER, BASELINE, progress);
    return canvas;
}

static bool painted(const Canvas *canvas, int bar, int rows_above_baseline)
{
    return canvas_pixel_at(canvas, LEFT + bar * STEP + 2, BASELINE - rows_above_baseline) == COLOR;
}

static void nothing_is_drawn_at_zero_progress(void)
{
    Canvas canvas = drawn(0);
    for (int bar = 0; bar < 5; bar++) {
        CHECK(!painted(&canvas, bar, 1));
    }
}

static void every_bar_reaches_its_full_height_at_full_progress(void)
{
    Canvas canvas = drawn(BARS_FULL);
    CHECK(painted(&canvas, 2, 58));
    CHECK(!painted(&canvas, 2, 59));
    CHECK(painted(&canvas, 0, 22));
    CHECK(!painted(&canvas, 0, 23));
}

static void the_bars_rise_one_after_another(void)
{
    Canvas canvas = drawn(4);
    CHECK(painted(&canvas, 0, 11));
    CHECK(!painted(&canvas, 0, 12));
    CHECK(painted(&canvas, 2, 7));
    CHECK(!painted(&canvas, 3, 1));
    CHECK(!painted(&canvas, 4, 1));
}

int main(void)
{
    static const TestCase cases[] = {
        TEST_CASE(nothing_is_drawn_at_zero_progress),
        TEST_CASE(every_bar_reaches_its_full_height_at_full_progress),
        TEST_CASE(the_bars_rise_one_after_another),
    };
    return test_run_all(cases, TEST_CASE_COUNT(cases));
}
