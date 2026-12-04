#include "asset_pack_fixture.h"
#include "check.h"
#include "ui/logo.h"
#include "ui_test_theme.h"

enum {
    SCREEN_WIDTH = 240,
    SCREEN_HEIGHT = 222,
    ORIGIN_X = (SCREEN_WIDTH - FIXTURE_COLOR_WIDTH) / 2,
    ORIGIN_Y = (SCREEN_HEIGHT - FIXTURE_COLOR_HEIGHT) / 2 - 8,
    BOOT_MS = 1150
};

static Color pixels[SCREEN_WIDTH * SCREEN_HEIGHT];

static Theme logo_theme(void)
{
    Theme theme = TEST_THEME;
    theme.metrics.screen_width = SCREEN_WIDTH;
    theme.metrics.screen_height = SCREEN_HEIGHT;
    return theme;
}

static Canvas drawn(const Theme *theme, uint8_t level)
{
    Canvas canvas = canvas_make(pixels, (Rect){0, 0, SCREEN_WIDTH, SCREEN_HEIGHT});
    logo_draw(&canvas, theme, level);
    return canvas;
}

static int painted(const Canvas *canvas, const Theme *theme)
{
    int count = 0;
    for (int index = 0; index < SCREEN_WIDTH * SCREEN_HEIGHT; index++) {
        count += canvas->pixels[index] != theme->colors.background ? 1 : 0;
    }
    return count;
}

static void the_boot_fades_in_holds_and_fades_out(void)
{
    CHECK_EQUAL(0, logo_boot_level(0, BOOT_MS));
    uint8_t level = 0;
    for (uint32_t ms = 0; ms < 700; ms += 10) {
        CHECK(logo_boot_level(ms, BOOT_MS) >= level);
        level = logo_boot_level(ms, BOOT_MS);
    }
    CHECK_EQUAL(15, logo_boot_level(700, BOOT_MS));
    CHECK_EQUAL(15, logo_boot_level(1000, BOOT_MS));
    CHECK(logo_boot_level(1100, BOOT_MS) < 15);
    CHECK(logo_boot_level(1100, BOOT_MS) > 0);
    CHECK_EQUAL(0, logo_boot_level(BOOT_MS, BOOT_MS));
    CHECK_EQUAL(0, logo_boot_level(BOOT_MS + 500, BOOT_MS));
}

static void the_logo_is_drawn_from_the_pack_near_the_screen_centre(void)
{
    Theme theme = logo_theme();
    asset_fixture_reset();
    CHECK(asset_pack_attach(asset_fixture_reader()));
    Canvas canvas = drawn(&theme, 15);
    CHECK_EQUAL(FIXTURE_RED, canvas_pixel_at(&canvas, ORIGIN_X + 1, ORIGIN_Y));
    CHECK_EQUAL(FIXTURE_BLUE, canvas_pixel_at(&canvas, ORIGIN_X, ORIGIN_Y + 2));
    CHECK_EQUAL(theme.colors.background, canvas_pixel_at(&canvas, 0, 0));
    CHECK(painted(&canvas, &theme) <= 6);
    asset_pack_detach();
}

static void a_lower_level_draws_a_dimmer_logo_and_zero_draws_none(void)
{
    Theme theme = logo_theme();
    asset_fixture_reset();
    CHECK(asset_pack_attach(asset_fixture_reader()));
    Canvas dim = drawn(&theme, 6);
    Color shown = canvas_pixel_at(&dim, ORIGIN_X + 1, ORIGIN_Y);
    CHECK(shown != FIXTURE_RED);
    CHECK(shown != theme.colors.background);
    Canvas none = drawn(&theme, 0);
    CHECK_EQUAL(0, painted(&none, &theme));
    asset_pack_detach();
}

static void without_a_pack_the_splash_is_just_the_background(void)
{
    Theme theme = logo_theme();
    asset_pack_detach();
    Canvas canvas = drawn(&theme, 15);
    CHECK_EQUAL(0, painted(&canvas, &theme));
}

int main(void)
{
    static const TestCase cases[] = {
        TEST_CASE(the_boot_fades_in_holds_and_fades_out),
        TEST_CASE(the_logo_is_drawn_from_the_pack_near_the_screen_centre),
        TEST_CASE(a_lower_level_draws_a_dimmer_logo_and_zero_draws_none),
        TEST_CASE(without_a_pack_the_splash_is_just_the_background),
    };
    return test_run_all(cases, TEST_CASE_COUNT(cases));
}
