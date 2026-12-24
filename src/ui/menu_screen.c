#include "ui/menu_screen.h"

#include <stddef.h>

#include "ui/header.h"
#include "ui/list_navigation.h"
#include "ui/navigation.h"

enum {
    EDIT_TEXT_CAPACITY = 32
};

static char edit_text[EDIT_TEXT_CAPACITY];

static bool is_shown(const MenuItem *item)
{
    return item->shown == NULL || item->shown(item->shown_context);
}

static bool card_shown(const MenuScreen *menu)
{
    return menu->config.card.draw != NULL && theme_is_portrait(menu->config.theme) &&
           is_shown(&menu->config.items[0]);
}

static int item_count(const void *context)
{
    const MenuScreen *menu = context;
    int count = 0;
    for (int index = 0; index < menu->config.item_count; index++) {
        count += is_shown(&menu->config.items[index]) ? 1 : 0;
    }
    return count;
}

static const MenuItem *shown_item(const MenuScreen *menu, int position)
{
    int remaining = position;
    int first = card_shown(menu) ? 1 : 0;
    for (int step = 0; step < menu->config.item_count; step++) {
        const MenuItem *item = &menu->config.items[(first + step) % menu->config.item_count];
        if (!is_shown(item)) {
            continue;
        }
        if (remaining == 0) {
            return item;
        }
        remaining--;
    }
    return &menu->config.items[menu->config.item_count - 1];
}

static const char *item_label(const void *context, int index)
{
    return shown_item(context, index)->label;
}

static void bracket_value(const char *value)
{
    int length = 0;
    edit_text[length++] = '<';
    edit_text[length++] = ' ';
    for (; value != NULL && *value != '\0' && length < EDIT_TEXT_CAPACITY - 3; value++) {
        edit_text[length++] = *value;
    }
    edit_text[length++] = ' ';
    edit_text[length++] = '>';
    edit_text[length] = '\0';
}

static const char *item_value(const void *context, int index)
{
    const MenuScreen *menu = context;
    const MenuItem *item = shown_item(menu, index);
    const char *value = item->value != NULL ? item->value(item->context) : NULL;
    if (item != menu->editing) {
        return value;
    }
    bracket_value(value);
    return edit_text;
}

static bool item_opens(const void *context, int index)
{
    return shown_item(context, index)->opens;
}

static ScreenAction select_item(void *context, int index)
{
    MenuScreen *menu = context;
    const MenuItem *item = shown_item(menu, index);
    if (item->range != NULL) {
        menu->editing = item;
        menu->original = item->range->current(item->context);
        return screen_action_none();
    }
    return item->select != NULL ? item->select(item->context) : screen_action_none();
}

static int stepped(const MenuRange *range, int value, int step)
{
    int next = value + step;
    return next < 0 ? 0 : (next >= range->count ? range->count - 1 : next);
}

static ScreenAction edit_key(MenuScreen *menu, KeyEvent event)
{
    const MenuRange *range = menu->editing->range;
    void *context = menu->editing->context;
    Navigation navigation = navigation_from_key(event);
    switch (navigation.intent) {
    case NAVIGATION_PREVIOUS:
    case NAVIGATION_NEXT:
        range->set(context, stepped(range, range->current(context),
                                    navigation.intent == NAVIGATION_NEXT ? 1 : -1));
        return screen_action_none();
    case NAVIGATION_SELECT:
        range->commit(context);
        menu->editing = NULL;
        return screen_action_none();
    case NAVIGATION_BACK:
    case NAVIGATION_HOME:
        range->set(context, menu->original);
        menu->editing = NULL;
        return screen_action_none();
    default:
        return screen_action_none();
    }
}

static bool panel_below(const MenuScreen *menu)
{
    const MenuPanel *panel = &menu->config.panel;
    return panel->width > 0 && panel->draw != NULL && theme_is_portrait(menu->config.theme);
}

static int rows_above_panel(const MenuScreen *menu)
{
    const Theme *theme = menu->config.theme;
    int room = (theme_content_area(theme).height - menu->config.panel.min_height) /
               theme->metrics.row_height;
    int count = item_count(menu);
    int rows = count < room ? count : room;
    return rows > 0 ? rows : 1;
}

static void fit_list(MenuScreen *menu)
{
    if (card_shown(menu)) {
        menu->list.visible_rows = item_count(menu);
        return;
    }
    menu->list.visible_rows = panel_below(menu) ? rows_above_panel(menu) : 0;
}

static ScreenAction handle_key(void *context, KeyEvent event, uint32_t now_ms)
{
    MenuScreen *menu = context;
    if (menu->editing != NULL) {
        return edit_key(menu, event);
    }
    fit_list(menu);
    ListSelection selection = {.select = select_item, .hold = NULL, .context = menu};
    return list_navigation_handle(&menu->list, event, now_ms, selection);
}

static void enter(void *context, uint32_t now_ms)
{
    MenuScreen *menu = context;
    menu->now_ms = now_ms;
    list_view_restart_marquee(&menu->list, now_ms);
}

static void update(void *context, uint32_t now_ms)
{
    MenuScreen *menu = context;
    menu->now_ms = now_ms;
    fit_list(menu);
    const MenuPanel *panel = &menu->config.panel;
    if (panel->width > 0 && panel->update != NULL) {
        panel->update(panel->context, now_ms);
    }
}

static int rows_beside_card(const void *context)
{
    return item_count(context) - 1;
}

static void draw_with_card(const MenuScreen *menu, Canvas *canvas, Rect content)
{
    const MenuCard *card = &menu->config.card;
    int rows = rows_beside_card(menu);
    bool card_selected = menu->list.selected == rows;
    ListModel model = menu->model;
    model.count = rows_beside_card;
    Theme theme = *menu->config.theme;
    ListView list = menu->list;
    list.model = &model;
    list.theme = &theme;
    list.visible_rows = rows;
    list.top = 0;
    if (card_selected) {
        list.selected = 0;
        theme.colors.row_highlight = theme.colors.background;
        theme.colors.selection_text = theme.colors.text;
    }
    canvas_fill_rect(canvas, content, menu->config.theme->colors.background);
    Rect above = {content.x, content.y, content.width, rows * theme.metrics.row_height};
    list_view_draw(&list, canvas, above, menu->now_ms);
    Rect below = {content.x, content.y + content.height - card->height, content.width,
                  card->height};
    card->draw(card->context, canvas, below, card_selected);
}

static void draw(void *context, Canvas *canvas)
{
    const MenuScreen *menu = context;
    const Theme *theme = menu->config.theme;
    const MenuPanel *panel = &menu->config.panel;
    Rect content = theme_content_area(theme);
    header_draw(canvas, theme, menu->config.title);
    if (card_shown(menu)) {
        draw_with_card(menu, canvas, content);
        return;
    }
    if (panel->width <= 0 || panel->draw == NULL) {
        list_view_draw(&menu->list, canvas, content, menu->now_ms);
        return;
    }
    if (panel_below(menu)) {
        int height = list_view_rows(&menu->list) * theme->metrics.row_height;
        Rect list = {content.x, content.y, content.width, height};
        Rect below = {content.x, content.y + height, content.width, content.height - height};
        list_view_draw(&menu->list, canvas, list, menu->now_ms);
        panel->draw(panel->context, canvas, below);
        return;
    }
    Rect column = {content.x, content.y, content.width - panel->width, content.height};
    Rect side = {column.x + column.width, content.y, panel->width, content.height};
    int height = menu->config.item_count * theme->metrics.row_height;
    Rect list = column;
    if (height < column.height) {
        canvas_fill_rect(canvas, column, theme->colors.background);
        list = (Rect){column.x, column.y + (column.height - height) / 2, column.width, height};
    }
    list_view_draw(&menu->list, canvas, list, menu->now_ms);
    panel->draw(panel->context, canvas, side);
}

Screen *menu_screen_init(MenuScreen *menu, MenuConfig config)
{
    *menu = (MenuScreen){.config = config};
    menu->model = (ListModel){.context = menu,
                              .count = item_count,
                              .label = item_label,
                              .detail = item_value,
                              .opens = item_opens};
    list_view_init(&menu->list, &menu->model, config.theme, 0);
    menu->screen = (Screen){
        .title = config.title,
        .context = menu,
        .select_on_press = true,
        .enter = enter,
        .handle_key = handle_key,
        .update = update,
        .draw = draw,
    };
    return &menu->screen;
}

ScreenAction menu_open_screen(void *screen)
{
    return screen_action_push(screen);
}
