#include "ui/status_bar.h"

#include "core/string_builder.h"
#include "gfx/text.h"
#include "ui/asset_ids.h"
#include "ui/icons.h"
#include "ui/label.h"

enum {
    FILL_INSET = 2,
    NUB_DIVISOR = 5,
    BLUETOOTH_WIDTH_TENTHS = 8,
    MODE_ICON_DIVISOR = 6,
    TENTHS = 10,
    FULL_PERCENT = 100
};

static int icon_top(const Theme *theme)
{
    int band = theme->metrics.status_height > 0 ? theme->metrics.status_height
                                                : theme->metrics.header_height;
    return (band - theme->metrics.status_icon_size) / 2;
}

static int nub_width(int size)
{
    return size / NUB_DIVISOR > 0 ? size / NUB_DIVISOR : 1;
}

Rect status_bar_playback_area(const Theme *theme)
{
    int size = theme->metrics.status_icon_size;
    return (Rect){theme->metrics.padding, icon_top(theme), size, size};
}

Rect status_bar_bluetooth_area(const Theme *theme)
{
    Rect playback = status_bar_playback_area(theme);
    int width = playback.width * BLUETOOTH_WIDTH_TENTHS / TENTHS;
    return (Rect){playback.x + playback.width + theme->metrics.padding / 2, playback.y,
                  width > 0 ? width : 1, playback.height};
}

Rect status_bar_battery_area(const Theme *theme)
{
    int size = theme->metrics.status_icon_size;
    int width = 2 * size + nub_width(size);
    return (Rect){theme->metrics.screen_width - theme->metrics.padding - width, icon_top(theme),
                  width, size};
}

int status_bar_battery_fill_width(uint8_t percent, int inner_width)
{
    int clamped = percent < FULL_PERCENT ? percent : FULL_PERCENT;
    int width = clamped * inner_width / FULL_PERCENT;
    return clamped > 0 && width == 0 ? 1 : width;
}

void status_bar_percent_text(uint8_t percent, char *text, size_t capacity)
{
    StringBuilder builder = string_builder_make(text, capacity);
    string_builder_append_unsigned(&builder, percent < FULL_PERCENT ? percent : FULL_PERCENT);
    string_builder_append_char(&builder, '%');
}

static int percent_gap(const Theme *theme)
{
    return theme->metrics.padding / 2 > 0 ? theme->metrics.padding / 2 : 1;
}

Rect status_bar_percent_area(const Theme *theme, const char *text)
{
    Rect battery = status_bar_battery_area(theme);
    int width = text_width(theme->fonts.small, text);
    return (Rect){battery.x - percent_gap(theme) - width, battery.y, width, battery.height};
}

static void draw_percent(Canvas *canvas, const Theme *theme, uint8_t percent)
{
    char text[STATUS_BAR_PERCENT_CAPACITY];
    status_bar_percent_text(percent, text, sizeof text);
    Rect area = status_bar_percent_area(theme, text);
    TextStyle style = {.font = theme->fonts.small, .color = theme->colors.header_text};
    label_draw(canvas, style,
               (Label){.area = label_centered_area(style.font, area, text), .text = text});
}

static Color battery_color(const Theme *theme, StatusBarState state)
{
    if (state.charging) {
        return theme->colors.success;
    }
    return state.battery_percent <= STATUS_BAR_LOW_BATTERY_PERCENT ? theme->colors.danger
                                                                   : theme->colors.header_text;
}

static void draw_battery(Canvas *canvas, const Theme *theme, StatusBarState state)
{
    Rect area = status_bar_battery_area(theme);
    int size = theme->metrics.status_icon_size;
    int inner_width = 2 * size - 2 * FILL_INSET;
    int width = state.charging ? inner_width
                               : status_bar_battery_fill_width(state.battery_percent, inner_width);
    Color color = battery_color(theme, state);
    icon_draw(canvas, ASSET_BATTERY, area, color);
    if (width > 0) {
        Canvas fill =
            canvas_clipped(canvas, (Rect){area.x + FILL_INSET, area.y, width, area.height});
        icon_draw(&fill, ASSET_BATTERY_FILL, area, color);
    }
    if (state.charging) {
        icon_draw(canvas, ASSET_BOLT_TINY, area, theme->colors.header_background);
    }
}

static int draw_mode(Canvas *canvas, const Theme *theme, int x, uint32_t asset, const char *text)
{
    Rect playback = status_bar_playback_area(theme);
    Rect icon = {x, playback.y, playback.width + playback.width / MODE_ICON_DIVISOR,
                 playback.height};
    icon_draw(canvas, asset, icon, theme->colors.header_text);
    x += icon.width + percent_gap(theme) / 2;
    TextStyle style = {.font = theme->fonts.small, .color = theme->colors.header_text};
    int width = text_width(style.font, text);
    Rect area = {x, playback.y, width, playback.height};
    label_draw(canvas, style,
               (Label){.area = label_centered_area(style.font, area, text), .text = text});
    return x + width + percent_gap(theme);
}

void status_bar_draw(Canvas *canvas, const Theme *theme, StatusBarState state)
{
    Rect icon = status_bar_playback_area(theme);
    Color color = theme->colors.header_text;
    if (state.playback == STATUS_PLAYBACK_PLAYING) {
        icon_draw(canvas, ASSET_PLAY_SMALL, icon, color);
    } else if (state.playback == STATUS_PLAYBACK_PAUSED) {
        icon_draw(canvas, ASSET_PAUSE_SMALL, icon, color);
    }
    if (state.bluetooth != STATUS_BLUETOOTH_OFF) {
        Color tint =
            state.bluetooth == STATUS_BLUETOOTH_CONNECTED ? color : theme->colors.text_tertiary;
        icon_draw(canvas, ASSET_BLUETOOTH_SMALL, status_bar_bluetooth_area(theme), tint);
    }
    Rect last = state.bluetooth != STATUS_BLUETOOTH_OFF ? status_bar_bluetooth_area(theme) : icon;
    int x = last.x + last.width + percent_gap(theme);
    if (state.repeat != STATUS_REPEAT_OFF) {
        x = draw_mode(canvas, theme, x, ASSET_REPEAT_SMALL,
                      state.repeat == STATUS_REPEAT_ONE ? "1" : "ALL");
    }
    if (state.shuffle != STATUS_SHUFFLE_OFF) {
        draw_mode(canvas, theme, x, ASSET_SHUFFLE_SMALL,
                  state.shuffle == STATUS_SHUFFLE_ALBUMS ? "A" : "S");
    }
    if (state.battery_known) {
        draw_battery(canvas, theme, state);
        draw_percent(canvas, theme, state.battery_percent);
    }
}
