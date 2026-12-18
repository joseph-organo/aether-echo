#include "check.h"
#include "gfx/canvas.h"

enum {
    CANVAS_X = 0,
    CANVAS_Y = 10,
    CANVAS_WIDTH = 4,
    CANVAS_HEIGHT = 3,
    PIXEL_COUNT = CANVAS_WIDTH * CANVAS_HEIGHT,
    PAINT = 0x1234,
    BACKGROUND = 0x0101
};

static Color pixels[PIXEL_COUNT];

static Canvas make_strip_canvas(void)
{
    Canvas canvas = canvas_make(pixels, (Rect){CANVAS_X, CANVAS_Y, CANVAS_WIDTH, CANVAS_HEIGHT});
    for (int index = 0; index < PIXEL_COUNT; index++) {
        pixels[index] = BACKGROUND;
    }
    return canvas;
}

static int count_pixels_of(Color color)
{
    int count = 0;
    for (int index = 0; index < PIXEL_COUNT; index++) {
        count += pixels[index] == color ? 1 : 0;
    }
    return count;
}

static void round_corners_paints_the_corners_and_keeps_the_middle(void)
{
    static Color square[20 * 20];
    Canvas canvas = canvas_make(square, (Rect){0, 0, 20, 20});
    canvas_clear(&canvas, PAINT);
    canvas_round_corners(&canvas, (Rect){0, 0, 20, 20}, 8, BACKGROUND);
    CHECK_EQUAL(BACKGROUND, canvas_pixel_at(&canvas, 0, 0));
    CHECK_EQUAL(BACKGROUND, canvas_pixel_at(&canvas, 19, 0));
    CHECK_EQUAL(BACKGROUND, canvas_pixel_at(&canvas, 0, 19));
    CHECK_EQUAL(BACKGROUND, canvas_pixel_at(&canvas, 19, 19));
    CHECK_EQUAL(PAINT, canvas_pixel_at(&canvas, 10, 0));
    CHECK_EQUAL(PAINT, canvas_pixel_at(&canvas, 0, 10));
    CHECK_EQUAL(PAINT, canvas_pixel_at(&canvas, 10, 10));
}

static void fills_of_every_width_cover_exactly_their_pixels(void)
{
    static Color row[24];
    for (int width = 1; width <= 9; width++) {
        for (int index = 0; index < 24; index++) {
            row[index] = BACKGROUND;
        }
        Canvas canvas = canvas_make(row, (Rect){0, 0, 24, 1});
        canvas_fill_rect(&canvas, (Rect){3, 0, width, 1}, PAINT);
        for (int x = 0; x < 24; x++) {
            CHECK_EQUAL(x >= 3 && x < 3 + width ? PAINT : BACKGROUND, row[x]);
        }
    }
}

static void round_corners_without_a_radius_change_nothing(void)
{
    static Color square[20 * 20];
    Canvas canvas = canvas_make(square, (Rect){0, 0, 20, 20});
    canvas_clear(&canvas, PAINT);
    canvas_round_corners(&canvas, (Rect){0, 0, 20, 20}, 0, BACKGROUND);
    CHECK_EQUAL(PAINT, canvas_pixel_at(&canvas, 0, 0));
    CHECK_EQUAL(PAINT, canvas_pixel_at(&canvas, 19, 19));
}

static void clear_paints_every_pixel(void)
{
    Canvas canvas = make_strip_canvas();
    canvas_clear(&canvas, PAINT);
    CHECK_EQUAL(PIXEL_COUNT, count_pixels_of(PAINT));
}

static void fill_rect_uses_screen_coordinates(void)
{
    Canvas canvas = make_strip_canvas();
    canvas_fill_rect(&canvas, (Rect){1, 11, 2, 1}, PAINT);
    CHECK_EQUAL(PAINT, canvas_pixel_at(&canvas, 1, 11));
    CHECK_EQUAL(PAINT, canvas_pixel_at(&canvas, 2, 11));
    CHECK_EQUAL(BACKGROUND, canvas_pixel_at(&canvas, 0, 11));
    CHECK_EQUAL(2, count_pixels_of(PAINT));
}

static void fill_rect_is_clipped_to_the_canvas(void)
{
    Canvas canvas = make_strip_canvas();
    canvas_fill_rect(&canvas, (Rect){-2, 5, 4, 7}, PAINT);
    CHECK_EQUAL(PAINT, canvas_pixel_at(&canvas, 0, 10));
    CHECK_EQUAL(PAINT, canvas_pixel_at(&canvas, 1, 11));
    CHECK_EQUAL(BACKGROUND, canvas_pixel_at(&canvas, 2, 10));
    CHECK_EQUAL(BACKGROUND, canvas_pixel_at(&canvas, 0, 12));
    CHECK_EQUAL(4, count_pixels_of(PAINT));
}

static void fill_rect_outside_the_canvas_changes_nothing(void)
{
    Canvas canvas = make_strip_canvas();
    canvas_fill_rect(&canvas, (Rect){0, 0, 4, 10}, PAINT);
    canvas_fill_rect(&canvas, (Rect){0, 13, 4, 5}, PAINT);
    CHECK_EQUAL(0, count_pixels_of(PAINT));
}

static void pixels_outside_the_canvas_read_as_black(void)
{
    Canvas canvas = make_strip_canvas();
    canvas_clear(&canvas, PAINT);
    CHECK_EQUAL(0, canvas_pixel_at(&canvas, 0, 9));
    CHECK_EQUAL(0, canvas_pixel_at(&canvas, CANVAS_WIDTH, 10));
}

static void a_clipped_canvas_only_paints_inside_its_clip(void)
{
    Canvas canvas = make_strip_canvas();
    Canvas clipped = canvas_clipped(&canvas, (Rect){1, 10, 2, 2});
    canvas_clear(&clipped, PAINT);
    CHECK_EQUAL(4, count_pixels_of(PAINT));
    CHECK_EQUAL(PAINT, canvas_pixel_at(&canvas, 2, 11));
    CHECK_EQUAL(BACKGROUND, canvas_pixel_at(&canvas, 0, 10));
}

static void clipping_can_only_shrink_the_drawable_area(void)
{
    Canvas canvas = make_strip_canvas();
    Canvas narrow = canvas_clipped(&canvas, (Rect){0, 10, 1, 3});
    Canvas widened = canvas_clipped(&narrow, (Rect){0, 0, 100, 100});
    canvas_clear(&widened, PAINT);
    CHECK_EQUAL(3, count_pixels_of(PAINT));
}

static void a_gradient_runs_from_its_top_color_to_its_bottom_color(void)
{
    Canvas canvas = make_strip_canvas();
    canvas_fill_gradient(&canvas, (Rect){0, 10, 4, 3}, 0x0000, 0xFFFF);
    CHECK_EQUAL(0x0000, canvas_pixel_at(&canvas, 0, 10));
    CHECK_EQUAL(0xFFFF, canvas_pixel_at(&canvas, 3, 12));
    Color middle = canvas_pixel_at(&canvas, 2, 11);
    CHECK(middle != 0x0000 && middle != 0xFFFF);
}

static void a_gradient_keeps_its_colors_when_clipped(void)
{
    Canvas canvas = make_strip_canvas();
    canvas_fill_gradient(&canvas, (Rect){0, 8, 4, 5}, 0x0000, 0xFFFF);
    CHECK_EQUAL(0xFFFF, canvas_pixel_at(&canvas, 1, 12));
}

static void blending_a_pixel_mixes_with_what_is_there(void)
{
    Canvas canvas = make_strip_canvas();
    canvas_clear(&canvas, 0x0000);
    canvas_blend_pixel(&canvas, (Point){1, 11}, 0xFFFF, 8);
    CHECK_EQUAL(0x8C51, canvas_pixel_at(&canvas, 1, 11));
    CHECK_EQUAL(0x0000, canvas_pixel_at(&canvas, 0, 11));
}

static void blending_respects_the_clip(void)
{
    Canvas canvas = make_strip_canvas();
    Canvas clipped = canvas_clipped(&canvas, (Rect){0, 10, 1, 1});
    canvas_blend_pixel(&clipped, (Point){2, 11}, PAINT, COLOR_ALPHA_OPAQUE);
    canvas_blend_pixel(&clipped, (Point){0, 10}, PAINT, COLOR_ALPHA_OPAQUE);
    CHECK_EQUAL(1, count_pixels_of(PAINT));
    CHECK_EQUAL(PAINT, canvas_pixel_at(&canvas, 0, 10));
}

static Color round_pixels[24 * 12];

static Canvas make_round_canvas(int width, int height)
{
    Canvas canvas = canvas_make(round_pixels, (Rect){0, 0, width, height});
    for (int index = 0; index < width * height; index++) {
        round_pixels[index] = BACKGROUND;
    }
    return canvas;
}

static void a_round_rect_without_a_radius_is_a_plain_rect(void)
{
    Canvas canvas = make_round_canvas(8, 6);
    canvas_fill_round_rect(&canvas, (Rect){1, 1, 6, 4}, 0, PAINT);
    CHECK_EQUAL(PAINT, canvas_pixel_at(&canvas, 1, 1));
    CHECK_EQUAL(PAINT, canvas_pixel_at(&canvas, 6, 4));
    CHECK_EQUAL(BACKGROUND, canvas_pixel_at(&canvas, 0, 0));
    CHECK_EQUAL(BACKGROUND, canvas_pixel_at(&canvas, 7, 5));
}

static void a_round_rect_cuts_its_corners_and_keeps_its_edges_and_middle(void)
{
    Canvas canvas = make_round_canvas(12, 12);
    canvas_fill_round_rect(&canvas, (Rect){0, 0, 12, 12}, 5, PAINT);
    CHECK_EQUAL(BACKGROUND, canvas_pixel_at(&canvas, 0, 0));
    CHECK_EQUAL(BACKGROUND, canvas_pixel_at(&canvas, 11, 0));
    CHECK_EQUAL(BACKGROUND, canvas_pixel_at(&canvas, 0, 11));
    CHECK_EQUAL(BACKGROUND, canvas_pixel_at(&canvas, 11, 11));
    CHECK_EQUAL(PAINT, canvas_pixel_at(&canvas, 6, 0));
    CHECK_EQUAL(PAINT, canvas_pixel_at(&canvas, 0, 6));
    CHECK_EQUAL(PAINT, canvas_pixel_at(&canvas, 11, 6));
    CHECK_EQUAL(PAINT, canvas_pixel_at(&canvas, 6, 11));
    CHECK_EQUAL(PAINT, canvas_pixel_at(&canvas, 6, 6));
}

static void round_rect_corners_are_smoothed_and_mirrored(void)
{
    Canvas canvas = make_round_canvas(12, 12);
    canvas_fill_round_rect(&canvas, (Rect){0, 0, 12, 12}, 5, PAINT);
    int smoothed = 0;
    for (int y = 0; y < 5; y++) {
        for (int x = 0; x < 5; x++) {
            Color corner = canvas_pixel_at(&canvas, x, y);
            smoothed += corner != BACKGROUND && corner != PAINT ? 1 : 0;
            CHECK_EQUAL(corner, canvas_pixel_at(&canvas, 11 - x, y));
            CHECK_EQUAL(corner, canvas_pixel_at(&canvas, x, 11 - y));
            CHECK_EQUAL(corner, canvas_pixel_at(&canvas, 11 - x, 11 - y));
        }
    }
    CHECK(smoothed >= 4);
}

static void a_pill_is_round_at_both_ends(void)
{
    Canvas canvas = make_round_canvas(24, 6);
    canvas_fill_round_rect(&canvas, (Rect){0, 0, 24, 6}, 3, PAINT);
    CHECK_EQUAL(BACKGROUND, canvas_pixel_at(&canvas, 0, 0));
    CHECK_EQUAL(BACKGROUND, canvas_pixel_at(&canvas, 23, 5));
    CHECK_EQUAL(PAINT, canvas_pixel_at(&canvas, 12, 0));
    CHECK_EQUAL(PAINT, canvas_pixel_at(&canvas, 12, 5));
    CHECK_EQUAL(PAINT, canvas_pixel_at(&canvas, 3, 3));
    CHECK(canvas_pixel_at(&canvas, 0, 3) != BACKGROUND);
}

static void an_oversized_radius_is_limited_to_half_the_shorter_side(void)
{
    Canvas canvas = make_round_canvas(12, 6);
    canvas_fill_round_rect(&canvas, (Rect){0, 0, 12, 6}, 100, PAINT);
    CHECK_EQUAL(BACKGROUND, canvas_pixel_at(&canvas, 0, 0));
    CHECK_EQUAL(PAINT, canvas_pixel_at(&canvas, 6, 3));
    canvas_fill_round_rect(&canvas, (Rect){0, 0, 12, 6}, -4, PAINT);
    CHECK_EQUAL(PAINT, canvas_pixel_at(&canvas, 0, 0));
}

static void a_round_rect_stays_inside_the_clip(void)
{
    Canvas canvas = make_round_canvas(12, 12);
    Canvas clipped = canvas_clipped(&canvas, (Rect){3, 3, 4, 4});
    canvas_fill_round_rect(&clipped, (Rect){0, 0, 12, 12}, 5, PAINT);
    CHECK_EQUAL(BACKGROUND, canvas_pixel_at(&canvas, 2, 6));
    CHECK_EQUAL(BACKGROUND, canvas_pixel_at(&canvas, 7, 6));
    CHECK_EQUAL(BACKGROUND, canvas_pixel_at(&canvas, 6, 2));
    CHECK_EQUAL(BACKGROUND, canvas_pixel_at(&canvas, 6, 7));
    CHECK_EQUAL(PAINT, canvas_pixel_at(&canvas, 5, 5));
}

int main(void)
{
    static const TestCase cases[] = {
        TEST_CASE(clear_paints_every_pixel),
        TEST_CASE(fill_rect_uses_screen_coordinates),
        TEST_CASE(fill_rect_is_clipped_to_the_canvas),
        TEST_CASE(fill_rect_outside_the_canvas_changes_nothing),
        TEST_CASE(round_corners_paints_the_corners_and_keeps_the_middle),
        TEST_CASE(round_corners_without_a_radius_change_nothing),
        TEST_CASE(fills_of_every_width_cover_exactly_their_pixels),
        TEST_CASE(a_round_rect_without_a_radius_is_a_plain_rect),
        TEST_CASE(a_round_rect_cuts_its_corners_and_keeps_its_edges_and_middle),
        TEST_CASE(round_rect_corners_are_smoothed_and_mirrored),
        TEST_CASE(a_pill_is_round_at_both_ends),
        TEST_CASE(an_oversized_radius_is_limited_to_half_the_shorter_side),
        TEST_CASE(a_round_rect_stays_inside_the_clip),
        TEST_CASE(pixels_outside_the_canvas_read_as_black),
        TEST_CASE(a_clipped_canvas_only_paints_inside_its_clip),
        TEST_CASE(clipping_can_only_shrink_the_drawable_area),
        TEST_CASE(a_gradient_runs_from_its_top_color_to_its_bottom_color),
        TEST_CASE(a_gradient_keeps_its_colors_when_clipped),
        TEST_CASE(blending_a_pixel_mixes_with_what_is_there),
        TEST_CASE(blending_respects_the_clip),
    };
    return test_run_all(cases, TEST_CASE_COUNT(cases));
}
