#include <string.h>

#include "asset_pack_fixture.h"
#include "check.h"
#include "ui/header.h"
#include "ui/status_bar.h"
#include "ui_test_canvas.h"
#include "ui_test_theme.h"

enum {
    SCREEN_WIDTH = 480,
    HEADER_HEIGHT = 24,
    ICON_SIZE = 12,
    PADDING = 10,
    INSET = 112,
    LOW_BATTERY = 10,
    HALF_BATTERY = 50
};

static Color status_pixels[SCREEN_WIDTH * HEADER_HEIGHT];

static Theme status_theme(void)
{
    Theme theme = TEST_THEME;
    theme.metrics.screen_width = SCREEN_WIDTH;
    theme.metrics.header_height = HEADER_HEIGHT;
    theme.metrics.header_inset = INSET;
    theme.metrics.padding = PADDING;
    theme.metrics.status_icon_size = ICON_SIZE;
    return theme;
}

static Canvas draw_status(const Theme *theme, StatusBarState state)
{
    CHECK(asset_fixture_attach_committed());
    Canvas canvas = canvas_make(status_pixels, (Rect){0, 0, SCREEN_WIDTH, HEADER_HEIGHT});
    header_draw(&canvas, theme, "");
    status_bar_draw(&canvas, theme, state);
    return canvas;
}

static StatusBarState battery_at(uint8_t percent, bool charging)
{
    return (StatusBarState){.playback = STATUS_PLAYBACK_NONE,
                            .battery_known = true,
                            .battery_percent = percent,
                            .charging = charging};
}

static Rect battery_centre(const Rect *battery)
{
    return (Rect){battery->x + 9, battery->y + 3, 6, 6};
}

static void an_idle_player_without_a_battery_reading_draws_nothing(void)
{
    Theme theme = status_theme();
    Canvas canvas = draw_status(&theme, (StatusBarState){.playback = STATUS_PLAYBACK_NONE});
    Rect header = {0, 0, SCREEN_WIDTH, HEADER_HEIGHT - 1};
    CHECK(ui_test_area_has_only(&canvas, header, theme.colors.header_background));
}

static void a_playing_player_shows_the_play_icon_at_the_left(void)
{
    Theme theme = status_theme();
    Canvas canvas = draw_status(&theme, (StatusBarState){.playback = STATUS_PLAYBACK_PLAYING});
    Rect icon = status_bar_playback_area(&theme);
    CHECK(icon.x + icon.width <= INSET);
    CHECK(ui_test_area_has_color(&canvas, icon, theme.colors.header_text));
}

static void repeat_and_shuffle_show_beside_the_play_icon_only_when_on(void)
{
    Theme theme = status_theme();
    Rect icon = status_bar_playback_area(&theme);
    Rect beside = {icon.x + icon.width + 1, 0, 40, HEADER_HEIGHT - 1};
    Canvas quiet = draw_status(&theme, (StatusBarState){.playback = STATUS_PLAYBACK_PLAYING});
    CHECK(ui_test_area_has_only(&quiet, beside, theme.colors.header_background));
    Canvas repeating = draw_status(
        &theme, (StatusBarState){.playback = STATUS_PLAYBACK_PLAYING, .repeat = STATUS_REPEAT_ALL});
    CHECK(ui_test_area_has_color(&repeating, beside, theme.colors.header_text));
    Canvas shuffling = draw_status(&theme, (StatusBarState){.playback = STATUS_PLAYBACK_PLAYING,
                                                            .shuffle = STATUS_SHUFFLE_ALBUMS});
    CHECK(ui_test_area_has_color(&shuffling, beside, theme.colors.header_text));
}

static void a_paused_player_shows_two_bars(void)
{
    Theme theme = status_theme();
    Canvas canvas = draw_status(&theme, (StatusBarState){.playback = STATUS_PLAYBACK_PAUSED});
    Rect icon = status_bar_playback_area(&theme);
    Rect first = {icon.x + 3, icon.y + 3, 2, 6};
    Rect gap = {icon.x + 5, icon.y, 2, icon.height};
    Rect last = {icon.x + 7, icon.y + 3, 2, 6};
    CHECK(ui_test_area_has_only(&canvas, first, theme.colors.header_text));
    CHECK(!ui_test_area_has_color(&canvas, gap, theme.colors.header_text));
    CHECK(ui_test_area_has_only(&canvas, last, theme.colors.header_text));
}

static void the_battery_sits_inside_the_right_inset(void)
{
    Theme theme = status_theme();
    Canvas canvas = draw_status(&theme, battery_at(HALF_BATTERY, false));
    Rect battery = status_bar_battery_area(&theme);
    CHECK(battery.x >= SCREEN_WIDTH - INSET);
    CHECK(battery.x + battery.width <= SCREEN_WIDTH - PADDING);
    CHECK(ui_test_area_has_color(&canvas, battery, theme.colors.header_text));
}

static void the_fill_follows_the_charge(void)
{
    CHECK_EQUAL(0, status_bar_battery_fill_width(0, 16));
    CHECK_EQUAL(1, status_bar_battery_fill_width(1, 16));
    CHECK_EQUAL(8, status_bar_battery_fill_width(HALF_BATTERY, 16));
    CHECK_EQUAL(16, status_bar_battery_fill_width(100, 16));
    CHECK_EQUAL(16, status_bar_battery_fill_width(250, 16));
}

static void half_a_battery_is_filled_from_the_left(void)
{
    Theme theme = status_theme();
    Canvas canvas = draw_status(&theme, battery_at(HALF_BATTERY, false));
    Rect battery = status_bar_battery_area(&theme);
    Rect filled = {battery.x + 4, battery.y + 4, 6, 4};
    Rect empty = {battery.x + 15, battery.y + 4, 5, 4};
    CHECK(ui_test_area_has_only(&canvas, filled, theme.colors.header_text));
    CHECK(ui_test_area_has_only(&canvas, empty, theme.colors.header_background));
}

static void a_low_battery_is_drawn_in_the_danger_color(void)
{
    Theme theme = status_theme();
    Canvas canvas = draw_status(&theme, battery_at(LOW_BATTERY, false));
    Rect battery = status_bar_battery_area(&theme);
    CHECK(ui_test_area_has_color(&canvas, battery, theme.colors.danger));
    CHECK(!ui_test_area_has_color(&canvas, battery, theme.colors.header_text));
}

static void a_charging_battery_is_drawn_in_the_success_color(void)
{
    Theme theme = status_theme();
    Canvas canvas = draw_status(&theme, battery_at(LOW_BATTERY, true));
    Rect battery = status_bar_battery_area(&theme);
    CHECK(ui_test_area_has_color(&canvas, battery, theme.colors.success));
    CHECK(!ui_test_area_has_color(&canvas, battery, theme.colors.danger));
}

static void a_charging_battery_is_full_with_a_bolt_inside(void)
{
    Theme theme = status_theme();
    Rect battery = status_bar_battery_area(&theme);
    Rect centre = battery_centre(&battery);
    Canvas charging = draw_status(&theme, battery_at(LOW_BATTERY, true));
    CHECK(ui_test_area_has_color(&charging, centre, theme.colors.success));
    CHECK(ui_test_area_has_color(&charging, centre, theme.colors.header_background));
    Canvas resting = draw_status(&theme, battery_at(100, false));
    CHECK(ui_test_area_has_only(&resting, centre, theme.colors.header_text));
}

static void the_percentage_reads_as_a_number_and_a_percent_sign(void)
{
    char text[STATUS_BAR_PERCENT_CAPACITY];
    status_bar_percent_text(73, text, sizeof text);
    CHECK(strcmp("73%", text) == 0);
    status_bar_percent_text(100, text, sizeof text);
    CHECK(strcmp("100%", text) == 0);
    status_bar_percent_text(0, text, sizeof text);
    CHECK(strcmp("0%", text) == 0);
}

static void the_percentage_sits_just_left_of_the_battery(void)
{
    Theme theme = status_theme();
    Rect battery = status_bar_battery_area(&theme);
    Rect percent = status_bar_percent_area(&theme, "73%");
    CHECK(percent.width > 0);
    CHECK(percent.x + percent.width < battery.x);
    CHECK(percent.x + percent.width >= battery.x - theme.metrics.padding);
}

static void a_known_battery_shows_its_percentage(void)
{
    Theme theme = status_theme();
    Canvas canvas = draw_status(&theme, battery_at(HALF_BATTERY, false));
    Rect percent = status_bar_percent_area(&theme, "50%");
    CHECK(!ui_test_area_has_only(&canvas, percent, theme.colors.header_background));
    Canvas charging = draw_status(&theme, battery_at(HALF_BATTERY, true));
    CHECK(!ui_test_area_has_only(&charging, percent, theme.colors.header_background));
}

static void an_unknown_battery_shows_no_percentage(void)
{
    Theme theme = status_theme();
    StatusBarState state = battery_at(HALF_BATTERY, false);
    state.battery_known = false;
    Canvas canvas = draw_status(&theme, state);
    Rect percent = status_bar_percent_area(&theme, "50%");
    CHECK(ui_test_area_has_only(&canvas, percent, theme.colors.header_background));
}

int main(void)
{
    static const TestCase cases[] = {
        TEST_CASE(the_percentage_reads_as_a_number_and_a_percent_sign),
        TEST_CASE(the_percentage_sits_just_left_of_the_battery),
        TEST_CASE(a_known_battery_shows_its_percentage),
        TEST_CASE(an_unknown_battery_shows_no_percentage),
        TEST_CASE(an_idle_player_without_a_battery_reading_draws_nothing),
        TEST_CASE(a_playing_player_shows_the_play_icon_at_the_left),
        TEST_CASE(repeat_and_shuffle_show_beside_the_play_icon_only_when_on),
        TEST_CASE(a_paused_player_shows_two_bars),
        TEST_CASE(the_battery_sits_inside_the_right_inset),
        TEST_CASE(the_fill_follows_the_charge),
        TEST_CASE(half_a_battery_is_filled_from_the_left),
        TEST_CASE(a_low_battery_is_drawn_in_the_danger_color),
        TEST_CASE(a_charging_battery_is_drawn_in_the_success_color),
        TEST_CASE(a_charging_battery_is_full_with_a_bolt_inside),
    };
    return test_run_all(cases, TEST_CASE_COUNT(cases));
}
