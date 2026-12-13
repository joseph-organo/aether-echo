#include "app_screens.h"

#include <stddef.h>

#include "core/i18n.h"
#include "diagnostics_rows.h"

enum {
    RELEASE_HARDWARE_COUNT = 3,
    RELEASE_LOG_COUNT = 4
};

static MenuItem value_item(StringId label, const char *(*value)(const void *context))
{
    return (MenuItem){.label = i18n_text(label), .select = NULL, .context = NULL, .value = value};
}

void diagnostics_menu_build(AppScreens *screens, AppOptions *options, const Theme *theme)
{
    (void)options;
    MenuItem *hardware = screens->hardware_items;
    hardware[0] = value_item(STR_DIAG_BATTERY, diagnostics_row_battery);
    hardware[1] = value_item(STR_DIAG_JACK_SINGLE_ENDED, diagnostics_row_jack_single_ended);
    hardware[2] = value_item(STR_DIAG_JACK_BALANCED, diagnostics_row_jack_balanced);
    app_screens_build_menu(&screens->hardware, i18n_text(STR_DIAG_HARDWARE), hardware,
                           RELEASE_HARDWARE_COUNT, theme);
    MenuItem *logs = screens->boot_log_items;
    logs[0] = value_item(STR_DIAG_LAST_START, diagnostics_row_start);
    logs[1] = value_item(STR_DIAG_LAST_STEP, diagnostics_row_last_step);
    logs[2] = value_item(STR_DIAG_LAST_BATTERY, diagnostics_row_last_battery);
    logs[3] = value_item(STR_DIAG_LAST_USB, diagnostics_row_usb_last);
    app_screens_build_menu(&screens->boot_logs, i18n_text(STR_DIAG_BOOT_LOGS), logs,
                           RELEASE_LOG_COUNT, theme);
    MenuItem *items = screens->diagnostics_items;
    items[0] = value_item(STR_DIAG_FIRMWARE, diagnostics_row_firmware);
    items[1] = app_screens_open_item(i18n_text(STR_DIAG_KEY_TEST),
                                     test_pattern_screen_init(&screens->test_pattern));
    items[2] = app_screens_open_item(i18n_text(STR_DIAG_HARDWARE), &screens->hardware.screen);
    items[3] = app_screens_open_item(i18n_text(STR_DIAG_BOOT_LOGS), &screens->boot_logs.screen);
    app_screens_build_menu(&screens->diagnostics, i18n_text(STR_SETTINGS_OTHERS), items,
                           DIAGNOSTICS_TOP_COUNT, theme);
}
