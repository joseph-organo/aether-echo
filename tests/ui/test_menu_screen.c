#include <stdbool.h>
#include <stddef.h>
#include <string.h>

#include "asset_pack_fixture.h"
#include "check.h"
#include "ui/menu_screen.h"
#include "ui_test_canvas.h"
#include "ui_test_theme.h"

static Screen first_target = {.title = "first"};
static Screen second_target = {.title = "second"};
static Screen last_target = {.title = "last"};
static bool toggled;

static ScreenAction toggle(void *context)
{
    bool *flag = context;
    *flag = !*flag;
    return screen_action_none();
}

static const char *toggle_value(const void *context)
{
    const bool *flag = context;
    return *flag ? "A" : "B";
}

static const MenuItem ITEMS[] = {
    {.label = "A", .select = menu_open_screen, .context = &first_target, .opens = true},
    {.label = "B", .select = menu_open_screen, .context = &second_target},
    {.label = "A"},
    {.label = "B", .select = toggle, .context = &toggled, .value = toggle_value},
    {.label = "A", .select = menu_open_screen, .context = &last_target, .opens = true},
};

static MenuScreen menu;

static Screen *open_menu(void)
{
    toggled = false;
    MenuConfig config = {.title = "Menu", .items = ITEMS, .item_count = 5, .theme = &TEST_THEME};
    Screen *screen = menu_screen_init(&menu, config);
    screen->enter(screen->context, 0);
    return screen;
}

static ScreenAction press(Screen *screen, Key key, KeyGesture gesture)
{
    return screen->handle_key(screen->context, (KeyEvent){key, gesture}, 100);
}

static void next(Screen *screen, int times)
{
    for (int step = 0; step < times; step++) {
        press(screen, KEY_VOLUME_UP, KEY_GESTURE_PRESS);
    }
}

static int level;
static int committed_level;

static int range_current(const void *context)
{
    (void)context;
    return level;
}

static void range_set(void *context, int index)
{
    (void)context;
    level = index;
}

static void range_commit(void *context)
{
    (void)context;
    committed_level = level;
}

static const char *range_value(const void *context)
{
    static const char *const NAMES[] = {"0", "1", "2", "3", "4"};
    (void)context;
    return NAMES[level];
}

static const MenuRange RANGE = {
    .count = 5, .current = range_current, .set = range_set, .commit = range_commit};

static const MenuItem RANGE_ITEMS[] = {
    {.label = "Level", .value = range_value, .range = &RANGE},
    {.label = "Other"},
};

static Screen *open_range_menu(int start)
{
    level = start;
    committed_level = start;
    MenuConfig config = {
        .title = "Range", .items = RANGE_ITEMS, .item_count = 2, .theme = &TEST_THEME};
    Screen *screen = menu_screen_init(&menu, config);
    screen->enter(screen->context, 0);
    return screen;
}

static const char *shown_value(void)
{
    return menu.model.detail(menu.model.context, 0);
}

static void selecting_a_range_starts_editing_and_brackets_its_value(void)
{
    Screen *screen = open_range_menu(2);
    CHECK_EQUAL(0, strcmp("2", shown_value()));
    press(screen, KEY_PLAY, KEY_GESTURE_PRESS);
    CHECK_EQUAL(0, strcmp("< 2 >", shown_value()));
}

static void the_volume_keys_change_the_value_live_and_stop_at_the_ends(void)
{
    Screen *screen = open_range_menu(3);
    press(screen, KEY_PLAY, KEY_GESTURE_PRESS);
    press(screen, KEY_VOLUME_UP, KEY_GESTURE_PRESS);
    CHECK_EQUAL(4, level);
    press(screen, KEY_VOLUME_UP, KEY_GESTURE_REPEAT);
    CHECK_EQUAL(4, level);
    for (int step = 0; step < 6; step++) {
        press(screen, KEY_VOLUME_DOWN, KEY_GESTURE_PRESS);
    }
    CHECK_EQUAL(0, level);
    CHECK_EQUAL(3, committed_level);
}

static void selecting_again_commits_and_returns_to_the_list(void)
{
    Screen *screen = open_range_menu(1);
    press(screen, KEY_PLAY, KEY_GESTURE_PRESS);
    press(screen, KEY_VOLUME_UP, KEY_GESTURE_PRESS);
    ScreenAction done = press(screen, KEY_PLAY, KEY_GESTURE_PRESS);
    CHECK_EQUAL(SCREEN_ACTION_NONE, done.type);
    CHECK_EQUAL(2, committed_level);
    CHECK_EQUAL(0, strcmp("2", shown_value()));
    press(screen, KEY_VOLUME_UP, KEY_GESTURE_PRESS);
    CHECK_EQUAL(2, level);
    CHECK_EQUAL(1, menu.list.selected);
}

static void back_cancels_the_edit_and_restores_the_value(void)
{
    Screen *screen = open_range_menu(1);
    press(screen, KEY_PLAY, KEY_GESTURE_PRESS);
    press(screen, KEY_VOLUME_UP, KEY_GESTURE_PRESS);
    press(screen, KEY_VOLUME_UP, KEY_GESTURE_PRESS);
    CHECK_EQUAL(3, level);
    ScreenAction cancelled = press(screen, KEY_BACK, KEY_GESTURE_PRESS);
    CHECK_EQUAL(SCREEN_ACTION_NONE, cancelled.type);
    CHECK_EQUAL(1, level);
    CHECK_EQUAL(1, committed_level);
    CHECK_EQUAL(SCREEN_ACTION_POP, press(screen, KEY_BACK, KEY_GESTURE_PRESS).type);
}

static void the_menu_title_is_the_screen_title(void)
{
    Screen *screen = open_menu();
    CHECK(screen->title == menu.config.title);
}

static void selecting_the_first_item_opens_its_screen(void)
{
    Screen *screen = open_menu();
    ScreenAction action = press(screen, KEY_PLAY, KEY_GESTURE_PRESS);
    CHECK_EQUAL(SCREEN_ACTION_PUSH, action.type);
    CHECK(action.target == &first_target);
}

static void moving_next_then_selecting_opens_the_second_screen(void)
{
    Screen *screen = open_menu();
    next(screen, 1);
    CHECK(press(screen, KEY_PLAY, KEY_GESTURE_PRESS).target == &second_target);
}

static void previous_on_the_first_item_wraps_to_the_last_on_a_press(void)
{
    Screen *screen = open_menu();
    press(screen, KEY_VOLUME_DOWN, KEY_GESTURE_PRESS);
    CHECK(press(screen, KEY_PLAY, KEY_GESTURE_PRESS).target == &last_target);
}

static void a_repeated_previous_does_not_wrap(void)
{
    Screen *screen = open_menu();
    press(screen, KEY_VOLUME_DOWN, KEY_GESTURE_REPEAT);
    CHECK(press(screen, KEY_PLAY, KEY_GESTURE_PRESS).target == &first_target);
}

static void back_pops_and_a_long_back_goes_home(void)
{
    Screen *screen = open_menu();
    CHECK_EQUAL(SCREEN_ACTION_POP, press(screen, KEY_BACK, KEY_GESTURE_PRESS).type);
    CHECK_EQUAL(SCREEN_ACTION_POP_TO_ROOT, press(screen, KEY_BACK, KEY_GESTURE_LONG_PRESS).type);
}

static void an_item_without_an_action_does_nothing(void)
{
    Screen *screen = open_menu();
    next(screen, 2);
    CHECK_EQUAL(SCREEN_ACTION_NONE, press(screen, KEY_PLAY, KEY_GESTURE_PRESS).type);
}

static void an_item_action_can_change_state_in_place(void)
{
    Screen *screen = open_menu();
    next(screen, 3);
    CHECK_EQUAL(SCREEN_ACTION_NONE, press(screen, KEY_PLAY, KEY_GESTURE_PRESS).type);
    CHECK(toggled);
}

static void the_header_and_the_list_are_drawn(void)
{
    Screen *screen = open_menu();
    Canvas canvas = ui_test_canvas();
    screen->update(screen->context, 100);
    screen->draw(screen->context, &canvas);
    Rect header = {0, 0, 1, TEST_HEADER_HEIGHT - 1};
    Rect first_row = {0, TEST_HEADER_HEIGHT, 1, TEST_ROW_HEIGHT};
    CHECK(ui_test_area_has_only(&canvas, header, TEST_THEME.colors.header_background));
    CHECK(ui_test_area_has_only(&canvas, first_row, TEST_THEME.colors.row_highlight));
}

static void items_that_open_a_screen_show_a_chevron(void)
{
    CHECK(asset_fixture_attach_committed());
    Screen *screen = open_menu();
    Canvas canvas = ui_test_canvas();
    screen->update(screen->context, 100);
    screen->draw(screen->context, &canvas);
    Rect first_right = {TEST_SCREEN_WIDTH - 12, TEST_HEADER_HEIGHT, 12, TEST_ROW_HEIGHT};
    CHECK(ui_test_area_has_color(&canvas, first_right, TEST_THEME.colors.selection_text));
}

static bool second_shown;

static bool is_second_shown(const void *context)
{
    (void)context;
    return second_shown;
}

static const MenuItem SOMETIMES_ITEMS[] = {
    {.label = "A", .select = menu_open_screen, .context = &first_target},
    {.label = "B", .select = menu_open_screen, .context = &second_target, .shown = is_second_shown},
    {.label = "A", .select = menu_open_screen, .context = &last_target},
};

static Screen *open_sometimes_menu(bool shown)
{
    second_shown = shown;
    MenuConfig config = {
        .title = "Menu", .items = SOMETIMES_ITEMS, .item_count = 3, .theme = &TEST_THEME};
    Screen *screen = menu_screen_init(&menu, config);
    screen->enter(screen->context, 0);
    return screen;
}

static void a_hidden_item_is_skipped(void)
{
    Screen *screen = open_sometimes_menu(false);
    CHECK_EQUAL(2, menu.model.count(menu.model.context));
    next(screen, 1);
    CHECK(press(screen, KEY_PLAY, KEY_GESTURE_PRESS).target == &last_target);
}

static void an_item_appears_once_it_is_shown(void)
{
    Screen *screen = open_sometimes_menu(false);
    second_shown = true;
    CHECK_EQUAL(3, menu.model.count(menu.model.context));
    next(screen, 1);
    CHECK(press(screen, KEY_PLAY, KEY_GESTURE_PRESS).target == &second_target);
}

static Rect panel_area_seen;
static int panel_updates;

static void record_panel_update(void *context, uint32_t now_ms)
{
    (void)context;
    (void)now_ms;
    panel_updates++;
}

static void paint_panel(void *context, Canvas *canvas, Rect area)
{
    (void)context;
    panel_area_seen = area;
    canvas_fill_rect(canvas, area, TEST_THEME.colors.danger);
}

static void a_side_panel_takes_the_right_of_the_content(void)
{
    enum {
        PANEL_WIDTH = 12
    };
    panel_updates = 0;
    MenuConfig config = {.title = "Menu",
                         .items = ITEMS,
                         .item_count = 5,
                         .theme = &TEST_THEME,
                         .panel = {.width = PANEL_WIDTH,
                                   .update = record_panel_update,
                                   .draw = paint_panel,
                                   .context = NULL}};
    Screen *screen = menu_screen_init(&menu, config);
    screen->enter(screen->context, 0);
    screen->update(screen->context, 100);
    Canvas canvas = ui_test_canvas();
    screen->draw(screen->context, &canvas);
    Rect content = theme_content_area(&TEST_THEME);
    CHECK_EQUAL(1, panel_updates);
    CHECK_EQUAL(TEST_SCREEN_WIDTH - PANEL_WIDTH, panel_area_seen.x);
    CHECK_EQUAL(content.y, panel_area_seen.y);
    CHECK_EQUAL(PANEL_WIDTH, panel_area_seen.width);
    CHECK_EQUAL(content.height, panel_area_seen.height);
    Rect first_row_left = {0, TEST_HEADER_HEIGHT, TEST_SCREEN_WIDTH - PANEL_WIDTH, 1};
    CHECK(!ui_test_area_has_color(&canvas, first_row_left, TEST_THEME.colors.danger));
}

int main(void)
{
    static const TestCase cases[] = {
        TEST_CASE(the_menu_title_is_the_screen_title),
        TEST_CASE(selecting_a_range_starts_editing_and_brackets_its_value),
        TEST_CASE(the_volume_keys_change_the_value_live_and_stop_at_the_ends),
        TEST_CASE(selecting_again_commits_and_returns_to_the_list),
        TEST_CASE(back_cancels_the_edit_and_restores_the_value),
        TEST_CASE(items_that_open_a_screen_show_a_chevron),
        TEST_CASE(a_hidden_item_is_skipped),
        TEST_CASE(a_side_panel_takes_the_right_of_the_content),
        TEST_CASE(an_item_appears_once_it_is_shown),
        TEST_CASE(selecting_the_first_item_opens_its_screen),
        TEST_CASE(moving_next_then_selecting_opens_the_second_screen),
        TEST_CASE(previous_on_the_first_item_wraps_to_the_last_on_a_press),
        TEST_CASE(a_repeated_previous_does_not_wrap),
        TEST_CASE(back_pops_and_a_long_back_goes_home),
        TEST_CASE(an_item_without_an_action_does_nothing),
        TEST_CASE(an_item_action_can_change_state_in_place),
        TEST_CASE(the_header_and_the_list_are_drawn),
    };
    return test_run_all(cases, TEST_CASE_COUNT(cases));
}
