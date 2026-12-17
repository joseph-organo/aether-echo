#include "settings_screens.h"

#include "core/i18n.h"
#include "hal/audio.h"
#include "hal/clock.h"
#include "hal/system.h"

enum {
    BRIGHTNESS_LEVEL_COUNT = SETTINGS_BRIGHTNESS_MAX - SETTINGS_BRIGHTNESS_MIN + 1
};

enum {
    CHOICE_SHUFFLE,
    CHOICE_REPEAT,
    CHOICE_AUTO_OFF,
    CHOICE_TIMEOUT,
    CHOICE_BRIGHTNESS,
    CHOICE_ORIENTATION,
    CHOICE_GAIN,
    CHOICE_FILTER,
    CHOICE_BALANCE,
    CHOICE_OUTPUT,
    CHOICE_START,
    CHOICE_USB_MODE,
    CHOICE_LANGUAGE,
    CHOICE_NOW_PLAYING_VIEW,
    CHOICE_COVER_FLOW_SOURCE,
    CHOICE_RESCAN,
    CHOICE_EQUALIZER
};

static const StringId SHUFFLE_OPTIONS[SHUFFLE_MODE_COUNT] = {STR_OFF, STR_SETTINGS_SONGS,
                                                             STR_MENU_ALBUMS};
static const StringId REPEAT_OPTIONS[REPEAT_MODE_COUNT] = {STR_OFF, STR_SETTINGS_ONE,
                                                           STR_SETTINGS_ALL};
static const StringId AUTO_OFF_OPTIONS[AUTO_OFF_OPTION_COUNT] = {
    STR_OFF, STR_SETTINGS_MINUTES_1, STR_SETTINGS_MINUTES_5, STR_SETTINGS_MINUTES_10};
static const StringId TIMEOUT_OPTIONS[SCREEN_TIMEOUT_OPTION_COUNT] = {
    STR_SETTINGS_SECONDS_10, STR_SETTINGS_SECONDS_20, STR_SETTINGS_SECONDS_30,
    STR_SETTINGS_MINUTES_1,  STR_SETTINGS_MINUTES_2,  STR_SETTINGS_MINUTES_5,
    STR_SETTINGS_NEVER};
static const char *const BRIGHTNESS_OPTIONS[BRIGHTNESS_LEVEL_COUNT] = {"1", "2", "3", "4", "5",
                                                                       "6", "7", "8", "9", "10"};
static const StringId ORIENTATION_OPTIONS[ORIENTATION_COUNT] = {
    STR_SETTINGS_LANDSCAPE, STR_SETTINGS_PORTRAIT, STR_SETTINGS_PORTRAIT_FLIPPED};
static const StringId GAIN_OPTIONS[GAIN_LEVEL_COUNT] = {STR_SETTINGS_LOW, STR_SETTINGS_HIGH};
static const char *const FILTER_OPTIONS[DAC_FILTER_COUNT] = {"1", "2", "3", "4", "5"};
static const char *const BALANCE_OPTIONS[SETTINGS_BALANCE_STEPS] = {
    "L12", "L11", "L10", "L9", "L8", "L7", "L6", "L5", "L4", "L3",  "L2",  "L1", "0",
    "R1",  "R2",  "R3",  "R4", "R5", "R6", "R7", "R8", "R9", "R10", "R11", "R12"};
static const StringId OUTPUT_OPTIONS[OUTPUT_JACK_COUNT] = {STR_SETTINGS_AUTO, STR_SETTINGS_JACK_35,
                                                           STR_SETTINGS_JACK_44};
static const StringId OUTPUT_MESSAGES[OUTPUT_JACK_COUNT] = {
    STR_SETTINGS_OUTPUT_FOLLOWS, STR_SETTINGS_OUTPUT_USING_35, STR_SETTINGS_OUTPUT_USING_44};
static const StringId START_OPTIONS[START_SCREEN_COUNT] = {
    STR_SETTINGS_MAIN_MENU, STR_MENU_NOW_PLAYING, STR_MENU_ALBUMS,    STR_MENU_ARTISTS,
    STR_MENU_FAVORITES,     STR_MENU_PLAYLISTS,   STR_MENU_COVER_FLOW};
static const StringId COVER_FLOW_SOURCE_OPTIONS[COVER_FLOW_SOURCE_COUNT] = {
    STR_MENU_ALL_SONGS, STR_MENU_PLAYLISTS, STR_MENU_ARTISTS,
    STR_MENU_ALBUMS,    STR_MENU_GENRES,    STR_MENU_FAVORITES};
static const StringId NOW_PLAYING_VIEW_OPTIONS[NOW_PLAYING_VIEW_COUNT] = {
    STR_SETTINGS_VIEW_LYRICS, STR_SETTINGS_VIEW_DETAILS};
static const StringId LANGUAGE_OPTIONS[LANGUAGE_COUNT] = {
    STR_LANGUAGE_EN, STR_LANGUAGE_ZH, STR_LANGUAGE_JA, STR_LANGUAGE_KO, STR_LANGUAGE_DE,
    STR_LANGUAGE_FR, STR_LANGUAGE_ES, STR_LANGUAGE_IT, STR_LANGUAGE_PT, STR_LANGUAGE_NL,
    STR_LANGUAGE_SV, STR_LANGUAGE_DA, STR_LANGUAGE_NO, STR_LANGUAGE_FI};
static const StringId USB_MODE_OPTIONS[USB_MODE_COUNT] = {STR_SETTINGS_STORAGE, STR_SETTINGS_DAC};
static const StringId USB_MODE_MESSAGES[USB_MODE_COUNT] = {STR_SETTINGS_USB_DRIVES,
                                                           STR_SETTINGS_USB_SOUND};

static const Settings *settings_of(const void *context)
{
    const SettingsContext *settings = context;
    return &settings->store->settings;
}

static Settings *editable_settings(void *context)
{
    SettingsContext *settings = context;
    return &settings->store->settings;
}

static void save(SettingsContext *context)
{
    settings_store_capture(context->store, player_status(context->player));
    if (!settings_store_save(context->store)) {
        toast_show(context->toast, i18n_text(STR_SETTINGS_SAVE_FAILED), hal_clock_milliseconds());
    }
}

static void apply_and_save(SettingsContext *context)
{
    settings_store_apply_hardware(&context->store->settings);
    save(context);
}

static int current_shuffle(const void *context)
{
    const SettingsContext *settings = context;
    return (int)player_status(settings->player).shuffle;
}

static void choose_shuffle(void *context, int index)
{
    SettingsContext *settings = context;
    player_set_shuffle(settings->player, (ShuffleMode)index, hal_clock_microseconds());
    save(settings);
}

static int current_repeat(const void *context)
{
    const SettingsContext *settings = context;
    return (int)player_status(settings->player).repeat;
}

static void choose_repeat(void *context, int index)
{
    SettingsContext *settings = context;
    player_set_repeat(settings->player, (RepeatMode)index);
    save(settings);
}

static int current_timeout(const void *context)
{
    return settings_of(context)->screen_timeout;
}

static void choose_timeout(void *context, int index)
{
    SettingsContext *settings = context;
    editable_settings(context)->screen_timeout = (uint8_t)index;
    power_policy_set_timeout(settings->power, settings_screen_timeout_ms(settings_of(context)));
    hal_system_set_screen_timeout_ms(settings_screen_timeout_ms(settings_of(context)));
    save(settings);
}

static int current_auto_off(const void *context)
{
    return settings_of(context)->auto_off;
}

static void choose_auto_off(void *context, int index)
{
    SettingsContext *settings = context;
    editable_settings(context)->auto_off = (uint8_t)index;
    power_policy_set_auto_off(settings->power, settings_auto_off_ms(settings_of(context)),
                              hal_clock_milliseconds());
    save(settings);
}

static int current_brightness(const void *context)
{
    return settings_of(context)->brightness - SETTINGS_BRIGHTNESS_MIN;
}

static void preview_brightness(void *context, int index)
{
    editable_settings(context)->brightness = (uint8_t)(index + SETTINGS_BRIGHTNESS_MIN);
    settings_store_apply_hardware(settings_of(context));
}

static void choose_brightness(void *context, int index)
{
    preview_brightness(context, index);
    save(context);
}

static int current_orientation(const void *context)
{
    return (int)settings_of(context)->orientation;
}

static void choose_orientation(void *context, int index)
{
    editable_settings(context)->orientation = (Orientation)index;
    save(context);
}

static int current_gain(const void *context)
{
    return (int)settings_of(context)->gain;
}

static void choose_gain(void *context, int index)
{
    editable_settings(context)->gain = (GainLevel)index;
    apply_and_save(context);
}

static int current_filter(const void *context)
{
    return settings_of(context)->filter;
}

static void preview_filter(void *context, int index)
{
    editable_settings(context)->filter = (uint8_t)index;
    settings_store_apply_hardware(settings_of(context));
}

static void choose_filter(void *context, int index)
{
    preview_filter(context, index);
    save(context);
}

static int current_balance(const void *context)
{
    return settings_of(context)->balance;
}

static void preview_balance(void *context, int index)
{
    editable_settings(context)->balance = (uint8_t)index;
    settings_store_apply_hardware(settings_of(context));
}

static void choose_balance(void *context, int index)
{
    preview_balance(context, index);
    save(context);
}

static int current_output(const void *context)
{
    return (int)settings_of(context)->output;
}

static void choose_output(void *context, int index)
{
    SettingsContext *settings = context;
    editable_settings(context)->output = (OutputJack)index;
    apply_and_save(context);
    toast_show(settings->toast, i18n_text(OUTPUT_MESSAGES[index]), hal_clock_milliseconds());
}

static const char *describe_output(int current)
{
    HalAudioJack jack = hal_audio_jack();
    if (current != OUTPUT_AUTO || jack == HAL_AUDIO_JACK_NONE) {
        return i18n_text(OUTPUT_OPTIONS[current]);
    }
    return i18n_text(jack == HAL_AUDIO_JACK_BALANCED ? STR_SETTINGS_AUTO_44 : STR_SETTINGS_AUTO_35);
}

static int current_start(const void *context)
{
    return (int)settings_of(context)->start_screen;
}

static void choose_start(void *context, int index)
{
    editable_settings(context)->start_screen = (StartScreen)index;
    save(context);
}

static int current_usb_mode(const void *context)
{
    return (int)settings_of(context)->usb_mode;
}

static void choose_usb_mode(void *context, int index)
{
    SettingsContext *settings = context;
    editable_settings(context)->usb_mode = (UsbMode)index;
    apply_and_save(context);
    toast_show(settings->toast, i18n_text(USB_MODE_MESSAGES[index]), hal_clock_milliseconds());
}

static int current_language(const void *context)
{
    return (int)settings_of(context)->language;
}

static void choose_language(void *context, int index)
{
    SettingsContext *settings = context;
    editable_settings(context)->language = (Language)index;
    save(context);
    toast_show(settings->toast, i18n_text(STR_LANGUAGE_RESTART), hal_clock_milliseconds());
}

static int current_now_playing_view(const void *context)
{
    return (int)settings_of(context)->now_playing_view;
}

static void choose_now_playing_view(void *context, int index)
{
    editable_settings(context)->now_playing_view = (NowPlayingView)index;
    save(context);
}

static int current_cover_flow_source(const void *context)
{
    return (int)settings_of(context)->cover_flow_source;
}

static void choose_cover_flow_source(void *context, int index)
{
    editable_settings(context)->cover_flow_source = (CoverFlowSource)index;
    save(context);
}

static const SettingChoice CHOICES[SETTINGS_CHOICE_COUNT] = {
    [CHOICE_SHUFFLE] = {STR_SETTINGS_SHUFFLE, SHUFFLE_OPTIONS, NULL, SHUFFLE_MODE_COUNT,
                        current_shuffle, choose_shuffle, NULL, NULL},
    [CHOICE_REPEAT] = {STR_SETTINGS_REPEAT, REPEAT_OPTIONS, NULL, REPEAT_MODE_COUNT, current_repeat,
                       choose_repeat, NULL, NULL},
    [CHOICE_AUTO_OFF] = {STR_SETTINGS_AUTO_OFF, AUTO_OFF_OPTIONS, NULL, AUTO_OFF_OPTION_COUNT,
                         current_auto_off, choose_auto_off, NULL, NULL},
    [CHOICE_TIMEOUT] = {STR_SETTINGS_SCREEN_TIMEOUT, TIMEOUT_OPTIONS, NULL,
                        SCREEN_TIMEOUT_OPTION_COUNT, current_timeout, choose_timeout, NULL, NULL},
    [CHOICE_BRIGHTNESS] = {STR_SETTINGS_BRIGHTNESS, NULL, BRIGHTNESS_OPTIONS,
                           BRIGHTNESS_LEVEL_COUNT, current_brightness, choose_brightness, NULL,
                           preview_brightness},
    [CHOICE_ORIENTATION] = {STR_SETTINGS_ORIENTATION, ORIENTATION_OPTIONS, NULL, ORIENTATION_COUNT,
                            current_orientation, choose_orientation, NULL, NULL},
    [CHOICE_GAIN] = {STR_SETTINGS_GAIN, GAIN_OPTIONS, NULL, GAIN_LEVEL_COUNT, current_gain,
                     choose_gain, NULL, NULL},
    [CHOICE_FILTER] = {STR_SETTINGS_FILTER, NULL, FILTER_OPTIONS, DAC_FILTER_COUNT, current_filter,
                       choose_filter, NULL, preview_filter},
    [CHOICE_BALANCE] = {STR_SETTINGS_BALANCE, NULL, BALANCE_OPTIONS, SETTINGS_BALANCE_STEPS,
                        current_balance, choose_balance, NULL, preview_balance},
    [CHOICE_OUTPUT] = {STR_SETTINGS_OUTPUT, OUTPUT_OPTIONS, NULL, OUTPUT_JACK_COUNT, current_output,
                       choose_output, describe_output, NULL},
    [CHOICE_START] = {STR_SETTINGS_START_SCREEN, START_OPTIONS, NULL, START_SCREEN_COUNT,
                      current_start, choose_start, NULL, NULL},
    [CHOICE_USB_MODE] = {STR_SETTINGS_USB_MODE, USB_MODE_OPTIONS, NULL, USB_MODE_COUNT,
                         current_usb_mode, choose_usb_mode, NULL, NULL},
    [CHOICE_LANGUAGE] = {STR_LANGUAGE_TITLE, LANGUAGE_OPTIONS, NULL, LANGUAGE_COUNT,
                         current_language, choose_language, NULL, NULL},
    [CHOICE_NOW_PLAYING_VIEW] = {STR_SETTINGS_NOW_PLAYING_VIEW, NOW_PLAYING_VIEW_OPTIONS, NULL,
                                 NOW_PLAYING_VIEW_COUNT, current_now_playing_view,
                                 choose_now_playing_view, NULL, NULL},
    [CHOICE_COVER_FLOW_SOURCE] = {STR_SETTINGS_COVER_FLOW_SOURCE, COVER_FLOW_SOURCE_OPTIONS, NULL,
                                  COVER_FLOW_SOURCE_COUNT, current_cover_flow_source,
                                  choose_cover_flow_source, NULL, NULL},
};

static ScreenAction cycle_choice(void *context)
{
    SettingsEntry *entry = context;
    SettingsContext *settings = &entry->owner->context;
    int next = (entry->choice->current(settings) + 1) % entry->choice->option_count;
    entry->choice->choose(settings, next);
    return screen_action_none();
}

static int range_current(const void *context)
{
    const SettingsEntry *entry = context;
    return entry->choice->current(&entry->owner->context);
}

static void range_set(void *context, int index)
{
    SettingsEntry *entry = context;
    entry->choice->preview(&entry->owner->context, index);
}

static void range_commit(void *context)
{
    SettingsEntry *entry = context;
    save(&entry->owner->context);
}

static const char *choice_value(const void *context)
{
    const SettingsEntry *entry = context;
    int current = entry->choice->current(&entry->owner->context);
    if (current < 0 || current >= entry->choice->option_count) {
        return "";
    }
    if (entry->choice->describe != NULL) {
        return entry->choice->describe(current);
    }
    if (entry->choice->options != NULL) {
        return i18n_text(entry->choice->options[current]);
    }
    return entry->choice->plain_options[current];
}

static ScreenAction request_rescan(void *context)
{
    SettingsContext *settings = context;
    if (settings->rescan_requested != NULL) {
        *settings->rescan_requested = true;
    }
    return screen_action_none();
}

static void set_item(MenuItem *item, StringId label, ScreenAction (*select)(void *context),
                     void *context, const char *(*value)(const void *context))
{
    *item = (MenuItem){.label = i18n_text(label),
                       .select = select,
                       .context = context,
                       .value = value,
                       .opens = select != cycle_choice && select != request_rescan};
}

static void fill_choices(SettingsScreens *screens, MenuItem *items, const uint8_t *choices,
                         int count)
{
    for (int index = 0; index < count; index++) {
        if (choices[index] >= SETTINGS_CHOICE_COUNT) {
            continue;
        }
        const SettingChoice *choice = &CHOICES[choices[index]];
        SettingsEntry *entry = &screens->entries[choices[index]];
        set_item(&items[index], choice->title, cycle_choice, entry, choice_value);
        if (choice->preview != NULL) {
            MenuRange *range = &screens->ranges[screens->range_count++];
            *range = (MenuRange){.count = choice->option_count,
                                 .current = range_current,
                                 .set = range_set,
                                 .commit = range_commit};
            items[index].select = NULL;
            items[index].range = range;
        }
    }
}

static void init_section(MenuScreen *menu, StringId title, const MenuItem *items, int count,
                         const Theme *theme)
{
    menu_screen_init(
        menu, (MenuConfig){
                  .title = i18n_text(title), .items = items, .item_count = count, .theme = theme});
}

static const uint8_t PLAYBACK_CHOICES[SETTINGS_PLAYBACK_COUNT] = {CHOICE_SHUFFLE, CHOICE_REPEAT,
                                                                  CHOICE_RESCAN, CHOICE_USB_MODE};
static const uint8_t AUDIO_CHOICES[SETTINGS_AUDIO_COUNT] = {
    CHOICE_OUTPUT, CHOICE_GAIN, CHOICE_EQUALIZER, CHOICE_FILTER, CHOICE_BALANCE};
static const uint8_t DISPLAY_CHOICES[SETTINGS_DISPLAY_COUNT] = {
    CHOICE_START,       CHOICE_COVER_FLOW_SOURCE, CHOICE_NOW_PLAYING_VIEW, CHOICE_BRIGHTNESS,
    CHOICE_ORIENTATION, CHOICE_TIMEOUT,           CHOICE_AUTO_OFF,         CHOICE_LANGUAGE};

Screen *settings_screens_init(SettingsScreens *screens, SettingsContext context, const Theme *theme)
{
    screens->context = context;
    screens->range_count = 0;
    for (int index = 0; index < SETTINGS_CHOICE_COUNT; index++) {
        screens->entries[index] = (SettingsEntry){.choice = &CHOICES[index], .owner = screens};
    }
    fill_choices(screens, screens->playback_items, PLAYBACK_CHOICES, SETTINGS_PLAYBACK_COUNT);
    set_item(&screens->playback_items[2], STR_SETTINGS_RESCAN, request_rescan, &screens->context,
             NULL);
    init_section(&screens->playback, STR_SETTINGS_PLAYBACK, screens->playback_items,
                 SETTINGS_PLAYBACK_COUNT, theme);
    fill_choices(screens, screens->audio_items, AUDIO_CHOICES, SETTINGS_AUDIO_COUNT);
    set_item(&screens->audio_items[2], STR_SETTINGS_EQUALIZER, equalizer_screen_open,
             context.equalizer, equalizer_screen_summary);
    init_section(&screens->audio, STR_SETTINGS_AUDIO, screens->audio_items, SETTINGS_AUDIO_COUNT,
                 theme);
    fill_choices(screens, screens->display_items, DISPLAY_CHOICES, SETTINGS_DISPLAY_COUNT);
    init_section(&screens->display, STR_SETTINGS_DISPLAY_POWER, screens->display_items,
                 SETTINGS_DISPLAY_COUNT, theme);
    set_item(&screens->items[0], STR_SETTINGS_PLAYBACK, menu_open_screen, &screens->playback.screen,
             NULL);
    set_item(&screens->items[1], STR_SETTINGS_AUDIO, menu_open_screen, &screens->audio.screen,
             NULL);
    set_item(&screens->items[2], STR_BT_TITLE, bluetooth_screen_open, context.bluetooth,
             bluetooth_screen_summary);
    set_item(&screens->items[3], STR_SETTINGS_DISPLAY_POWER, menu_open_screen,
             &screens->display.screen, NULL);
    set_item(&screens->items[4], STR_SETTINGS_OTHERS, menu_open_screen, context.diagnostics, NULL);
    return menu_screen_init(&screens->menu, (MenuConfig){.title = i18n_text(STR_MENU_SETTINGS),
                                                         .items = screens->items,
                                                         .item_count = SETTINGS_TOP_COUNT,
                                                         .theme = theme});
}
