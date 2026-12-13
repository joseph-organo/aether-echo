#include <string.h>

#include "app_screens.h"
#include "check.h"
#include "default_theme.h"

static AppScreens screens;
static AppOptions options;

static void build(void)
{
    memset(&screens, 0, sizeof screens);
    diagnostics_menu_build(&screens, &options, &DEFAULT_THEME);
}

static bool has_row(const MenuConfig *menu, const char *label)
{
    for (int index = 0; index < menu->item_count; index++) {
        if (strcmp(menu->items[index].label, label) == 0) {
            return true;
        }
    }
    return false;
}

static void expect_rows(const MenuConfig *menu, const char *const *labels, size_t count)
{
    CHECK_EQUAL((int)count, menu->item_count);
    for (size_t index = 0; index < count; index++) {
        CHECK(has_row(menu, labels[index]));
    }
}

static void the_release_others_menu_has_the_firmware_key_test_and_two_groups(void)
{
    static const char *const ROWS[] = {"Firmware", "Key test", "Hardware Status",
                                       "Boot & Fault Logs"};
    build();
    expect_rows(&screens.diagnostics.config, ROWS, sizeof ROWS / sizeof ROWS[0]);
}

static void the_release_groups_keep_only_the_safe_rows(void)
{
    static const char *const HARDWARE[] = {"Battery", "Jack 3.5", "Jack 4.4"};
    static const char *const LOGS[] = {"Last start", "Last step", "Last battery", "Last USB"};
    build();
    expect_rows(&screens.hardware.config, HARDWARE, sizeof HARDWARE / sizeof HARDWARE[0]);
    expect_rows(&screens.boot_logs.config, LOGS, sizeof LOGS / sizeof LOGS[0]);
}

static void the_release_menus_have_no_tests_that_act_on_the_hardware(void)
{
    static const char *const DEVELOPER[] = {
        "Test tone",      "DMA tone",   "Tone 192k",     "Tone 176k", "Stall test", "Watchdog test",
        "Core 1",         "CPU clock",  "Core 1 decode", "LPC accel", "High RAM",   "Bluetooth",
        "Debug & Tuning", "Frame time", "Power taps",    "Boot hold"};
    build();
    const MenuConfig *menus[] = {&screens.diagnostics.config, &screens.hardware.config,
                                 &screens.boot_logs.config};
    for (size_t menu = 0; menu < sizeof menus / sizeof menus[0]; menu++) {
        for (size_t index = 0; index < sizeof DEVELOPER / sizeof DEVELOPER[0]; index++) {
            CHECK(!has_row(menus[menu], DEVELOPER[index]));
        }
    }
}

static void every_value_row_reads_without_a_selection(void)
{
    build();
    const MenuConfig *menus[] = {&screens.diagnostics.config, &screens.hardware.config,
                                 &screens.boot_logs.config};
    for (size_t menu = 0; menu < sizeof menus / sizeof menus[0]; menu++) {
        for (int index = 0; index < menus[menu]->item_count; index++) {
            const MenuItem *item = &menus[menu]->items[index];
            if (!item->opens) {
                CHECK(item->select == NULL);
                CHECK(item->value != NULL);
                CHECK(item->value(item->context) != NULL);
            }
        }
    }
}

int main(void)
{
    static const TestCase cases[] = {
        TEST_CASE(the_release_others_menu_has_the_firmware_key_test_and_two_groups),
        TEST_CASE(the_release_groups_keep_only_the_safe_rows),
        TEST_CASE(the_release_menus_have_no_tests_that_act_on_the_hardware),
        TEST_CASE(every_value_row_reads_without_a_selection),
    };
    return test_run_all(cases, TEST_CASE_COUNT(cases));
}
