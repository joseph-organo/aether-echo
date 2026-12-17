#pragma once

#include <stdint.h>

#include "core/i18n.h"
#include "core/power_policy.h"
#include "player.h"
#include "screens/bluetooth_screen.h"
#include "screens/equalizer_screen.h"
#include "settings_store.h"
#include "ui/menu_screen.h"
#include "ui/theme.h"
#include "ui/toast.h"

enum {
    SETTINGS_CHOICE_COUNT = 15,
    SETTINGS_RANGE_COUNT = 3,
    SETTINGS_TOP_COUNT = 5,
    SETTINGS_PLAYBACK_COUNT = 4,
    SETTINGS_AUDIO_COUNT = 5,
    SETTINGS_DISPLAY_COUNT = 8
};

typedef struct SettingsContext {
    SettingsStore *store;
    Player *player;
    PowerPolicy *power;
    Toast *toast;
    bool *rescan_requested;
    BluetoothScreen *bluetooth;
    EqualizerScreen *equalizer;
    Screen *diagnostics;
} SettingsContext;

typedef struct SettingChoice {
    StringId title;
    const StringId *options;
    const char *const *plain_options;
    int option_count;
    int (*current)(const void *context);
    void (*choose)(void *context, int index);
    const char *(*describe)(int current);
    void (*preview)(void *context, int index);
} SettingChoice;

typedef struct SettingsScreens SettingsScreens;

typedef struct SettingsEntry {
    const SettingChoice *choice;
    SettingsScreens *owner;
} SettingsEntry;

struct SettingsScreens {
    SettingsContext context;
    MenuScreen menu;
    MenuScreen playback;
    MenuScreen audio;
    MenuScreen display;
    SettingsEntry entries[SETTINGS_CHOICE_COUNT];
    MenuRange ranges[SETTINGS_RANGE_COUNT];
    int range_count;
    MenuItem items[SETTINGS_TOP_COUNT];
    MenuItem playback_items[SETTINGS_PLAYBACK_COUNT];
    MenuItem audio_items[SETTINGS_AUDIO_COUNT];
    MenuItem display_items[SETTINGS_DISPLAY_COUNT];
};

Screen *settings_screens_init(SettingsScreens *screens, SettingsContext context,
                              const Theme *theme);
