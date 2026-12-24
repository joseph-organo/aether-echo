#include "default_theme.h"

#include "fonts/fonts.h"
#include "hal/display.h"

const Theme DEFAULT_THEME = {
    .colors =
        {
            .background = COLOR_RGB(16, 17, 20),
            .text = COLOR_RGB(242, 242, 245),
            .text_secondary = COLOR_RGB(142, 142, 150),
            .text_tertiary = COLOR_RGB(98, 98, 106),
            .selection_background = COLOR_RGB(34, 96, 208),
            .selection_top = COLOR_RGB(82, 145, 240),
            .selection_shine = COLOR_RGB(120, 170, 248),
            .selection_text = COLOR_RGB(255, 255, 255),
            .header_background = COLOR_RGB(22, 23, 27),
            .header_top = COLOR_RGB(46, 47, 54),
            .header_text = COLOR_RGB(242, 242, 245),
            .divider = COLOR_RGB(48, 49, 56),
            .scrollbar_thumb = COLOR_RGB(96, 97, 106),
            .danger = COLOR_RGB(235, 77, 61),
            .success = COLOR_RGB(52, 199, 89),
            .chevron = COLOR_RGB(228, 227, 234),
            .row_highlight = COLOR_RGB(37, 40, 52),
        },
    .fonts =
        {
            .title = &FONT_ROBOTO_REGULAR_16,
            .body = &FONT_ROBOTO_REGULAR_16,
            .list = &FONT_ROBOTO_REGULAR_20,
            .small = &FONT_ROBOTO_REGULAR_12,
        },
    .metrics =
        {
            .screen_width = HAL_DISPLAY_WIDTH,
            .screen_height = HAL_DISPLAY_HEIGHT,
            .header_height = 24,
            .header_inset = 112,
            .row_height = 30,
            .padding = 10,
            .scrollbar_width = 3,
            .scrollbar_inset = 2,
            .detail_gap = 8,
            .status_icon_size = 12,
        },
    .marquee = {.pause_ms = 1200, .speed_px_per_s = 40, .gap_px = 32},
};

enum {
    PORTRAIT_STATUS_HEIGHT = 16,
    PORTRAIT_TITLE_HEIGHT = 24
};

enum {
    MENU_ROW_HEIGHT = 34,
    PORTRAIT_MENU_ROW_HEIGHT = 38
};

Theme default_menu_theme(const Theme *base)
{
    Theme theme = *base;
    theme.metrics.row_height =
        theme_is_portrait(base) ? PORTRAIT_MENU_ROW_HEIGHT : MENU_ROW_HEIGHT;
    theme.metrics.rounded_selection = true;
    return theme;
}

Theme default_cover_flow_theme(const Theme *base)
{
    Theme theme = *base;
    theme.fonts.title = &FONT_ROBOTO_REGULAR_20;
    return theme;
}

Theme default_theme_for(bool portrait)
{
    Theme theme = DEFAULT_THEME;
    if (portrait) {
        theme.metrics.screen_width = HAL_DISPLAY_SHORT_SIDE;
        theme.metrics.screen_height = HAL_DISPLAY_LONG_SIDE;
        theme.metrics.status_height = PORTRAIT_STATUS_HEIGHT;
        theme.metrics.header_height = PORTRAIT_STATUS_HEIGHT + PORTRAIT_TITLE_HEIGHT;
        theme.metrics.header_inset = theme.metrics.padding;
    }
    return theme;
}
