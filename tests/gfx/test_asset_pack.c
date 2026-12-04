#include "asset_pack_fixture.h"
#include "check.h"

enum {
    WIDTH = 80,
    HEIGHT = 6,
    BACKGROUND = 0
};

static Color pixels[WIDTH * HEIGHT];

static Canvas blank(void)
{
    Canvas canvas = canvas_make(pixels, (Rect){0, 0, WIDTH, HEIGHT});
    canvas_clear(&canvas, BACKGROUND);
    return canvas;
}

static void attach_fixture(void)
{
    asset_fixture_reset();
    CHECK(asset_pack_attach(asset_fixture_reader()));
}

static int painted(const Canvas *canvas)
{
    int count = 0;
    for (int index = 0; index < WIDTH * HEIGHT; index++) {
        count += canvas->pixels[index] != BACKGROUND ? 1 : 0;
    }
    return count;
}

static void a_pack_with_the_wrong_magic_or_version_is_refused(void)
{
    asset_fixture_reset();
    asset_fixture_corrupt(0, 'X');
    CHECK(!asset_pack_attach(asset_fixture_reader()));
    asset_fixture_reset();
    asset_fixture_corrupt(4, ASSET_PACK_VERSION + 1);
    CHECK(!asset_pack_attach(asset_fixture_reader()));
    asset_fixture_reset();
    asset_fixture_fail(true);
    CHECK(!asset_pack_attach(asset_fixture_reader()));
    asset_pack_detach();
}

static void an_asset_reports_its_size_and_unknown_ones_are_refused(void)
{
    int width = 0;
    int height = 0;
    attach_fixture();
    CHECK(asset_pack_size(FIXTURE_COLOR_ASSET, &width, &height));
    CHECK_EQUAL(FIXTURE_COLOR_WIDTH, width);
    CHECK_EQUAL(FIXTURE_COLOR_HEIGHT, height);
    CHECK(!asset_pack_size(3, &width, &height));
    Canvas canvas = blank();
    CHECK(!asset_pack_draw(&canvas, 3, (Point){0, 0}, 0, 15));
    CHECK_EQUAL(0, painted(&canvas));
    asset_pack_detach();
}

static void nothing_is_drawn_without_an_attached_pack(void)
{
    int width;
    int height;
    asset_pack_detach();
    Canvas canvas = blank();
    CHECK(!asset_pack_size(FIXTURE_COLOR_ASSET, &width, &height));
    CHECK(!asset_pack_draw(&canvas, FIXTURE_COLOR_ASSET, (Point){0, 0}, 0, 15));
    CHECK_EQUAL(0, painted(&canvas));
}

static void colour_pixels_land_at_the_origin_with_their_own_alpha(void)
{
    attach_fixture();
    Canvas canvas = blank();
    CHECK(asset_pack_draw(&canvas, FIXTURE_COLOR_ASSET, (Point){10, 2}, 0, 15));
    CHECK_EQUAL(FIXTURE_RED, canvas_pixel_at(&canvas, 11, 2));
    CHECK(canvas_pixel_at(&canvas, 12, 2) != BACKGROUND);
    CHECK(canvas_pixel_at(&canvas, 12, 2) != FIXTURE_GREEN);
    CHECK_EQUAL(BACKGROUND, canvas_pixel_at(&canvas, 10, 2));
    CHECK_EQUAL(BACKGROUND, canvas_pixel_at(&canvas, 13, 2));
    CHECK_EQUAL(BACKGROUND, canvas_pixel_at(&canvas, 11, 3));
    CHECK_EQUAL(FIXTURE_BLUE, canvas_pixel_at(&canvas, 10, 4));
    CHECK_EQUAL(FIXTURE_BLUE, canvas_pixel_at(&canvas, 12, 4));
    CHECK(canvas_pixel_at(&canvas, 13, 4) != FIXTURE_BLUE);
    CHECK_EQUAL(6, painted(&canvas));
    asset_pack_detach();
}

static void the_fade_level_scales_every_pixel(void)
{
    attach_fixture();
    Canvas canvas = blank();
    CHECK(asset_pack_draw(&canvas, FIXTURE_COLOR_ASSET, (Point){10, 2}, 0, 0));
    CHECK_EQUAL(0, painted(&canvas));
    CHECK(asset_pack_draw(&canvas, FIXTURE_COLOR_ASSET, (Point){10, 2}, 0, 7));
    Color half = canvas_pixel_at(&canvas, 11, 2);
    CHECK(half != BACKGROUND);
    CHECK(half != FIXTURE_RED);
    asset_pack_detach();
}

static void a_shape_is_drawn_in_the_tint_it_is_given(void)
{
    attach_fixture();
    Canvas canvas = blank();
    CHECK(asset_pack_draw(&canvas, FIXTURE_ALPHA_ASSET, (Point){5, 1}, FIXTURE_GREEN, 15));
    CHECK_EQUAL(FIXTURE_GREEN, canvas_pixel_at(&canvas, 5, 1));
    CHECK(canvas_pixel_at(&canvas, 6, 1) != BACKGROUND);
    CHECK(canvas_pixel_at(&canvas, 6, 1) != FIXTURE_GREEN);
    CHECK_EQUAL(BACKGROUND, canvas_pixel_at(&canvas, 7, 1));
    asset_pack_detach();
}

static void rows_outside_the_clip_are_not_read(void)
{
    attach_fixture();
    Canvas canvas = blank();
    uint32_t before = asset_fixture_reads();
    CHECK(asset_pack_draw(&canvas, FIXTURE_COLOR_ASSET, (Point){10, 1}, 0, 15));
    uint32_t whole = asset_fixture_reads() - before;
    Canvas strip = canvas_clipped(&canvas, (Rect){0, 3, WIDTH, 1});
    canvas_clear(&canvas, BACKGROUND);
    before = asset_fixture_reads();
    CHECK(asset_pack_draw(&strip, FIXTURE_COLOR_ASSET, (Point){10, 1}, 0, 15));
    CHECK(asset_fixture_reads() - before < whole);
    CHECK_EQUAL(BACKGROUND, canvas_pixel_at(&canvas, 11, 1));
    CHECK_EQUAL(FIXTURE_BLUE, canvas_pixel_at(&canvas, 10, 3));
    CHECK_EQUAL(4, painted(&canvas));
    asset_pack_detach();
}

static void a_clip_beside_the_picture_draws_nothing(void)
{
    attach_fixture();
    Canvas canvas = blank();
    Canvas right = canvas_clipped(&canvas, (Rect){40, 0, 40, HEIGHT});
    CHECK(asset_pack_draw(&right, FIXTURE_COLOR_ASSET, (Point){10, 1}, 0, 15));
    CHECK_EQUAL(0, painted(&canvas));
    asset_pack_detach();
}

static void a_wide_row_is_drawn_across_its_chunk_boundaries(void)
{
    attach_fixture();
    Canvas canvas = blank();
    CHECK(asset_pack_draw(&canvas, FIXTURE_WIDE_ASSET, (Point){0, 0}, 0, 15));
    for (int index = 0; index < FIXTURE_WIDE_COUNT; index++) {
        Color expected = index == FIXTURE_WIDE_GAP ? BACKGROUND
                         : index % 2 == 0          ? FIXTURE_RED
                                                   : FIXTURE_GREEN;
        CHECK_EQUAL(expected, canvas_pixel_at(&canvas, FIXTURE_WIDE_START + index, 0));
    }
    CHECK_EQUAL(BACKGROUND, canvas_pixel_at(&canvas, FIXTURE_WIDE_START - 1, 0));
    CHECK_EQUAL(FIXTURE_WIDE_COUNT - 1, painted(&canvas));
    asset_pack_detach();
}

static void a_failing_reader_draws_nothing_and_does_not_crash(void)
{
    attach_fixture();
    asset_fixture_fail(true);
    Canvas canvas = blank();
    CHECK(!asset_pack_draw(&canvas, FIXTURE_COLOR_ASSET, (Point){10, 2}, 0, 15));
    CHECK_EQUAL(0, painted(&canvas));
    asset_pack_detach();
}

int main(void)
{
    static const TestCase cases[] = {
        TEST_CASE(a_pack_with_the_wrong_magic_or_version_is_refused),
        TEST_CASE(an_asset_reports_its_size_and_unknown_ones_are_refused),
        TEST_CASE(nothing_is_drawn_without_an_attached_pack),
        TEST_CASE(colour_pixels_land_at_the_origin_with_their_own_alpha),
        TEST_CASE(the_fade_level_scales_every_pixel),
        TEST_CASE(a_shape_is_drawn_in_the_tint_it_is_given),
        TEST_CASE(rows_outside_the_clip_are_not_read),
        TEST_CASE(a_clip_beside_the_picture_draws_nothing),
        TEST_CASE(a_wide_row_is_drawn_across_its_chunk_boundaries),
        TEST_CASE(a_failing_reader_draws_nothing_and_does_not_crash),
    };
    return test_run_all(cases, TEST_CASE_COUNT(cases));
}
