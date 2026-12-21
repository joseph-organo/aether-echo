#include "cover_flow_screen.h"

#include <stddef.h>

#include "core/i18n.h"
#include "core/random.h"
#include "core/string_builder.h"
#include "draw_profile.h"
#include "hal/clock.h"
#include "ui/cover_flow.h"
#include "ui/label.h"
#include "ui/marquee.h"
#include "ui/navigation.h"

enum {
    NO_POSITION = -1,
    DESIGN_HEIGHT = 200,
    CENTER_TOP = 5,
    CENTER_SIZE = 134,
    SIDE_RADIUS_PERCENT = 57,
    TITLE_TOP = 145,
    ARTIST_TOP = 167,
    LINE_HEIGHT = 22,
    SHUFFLE_SIZE = 48,
    SHUFFLE_STROKE = 4,
    STACK_TITLE_TOP = 272,
    STACK_ARTIST_TOP = 294
};

static const CoverStackLayout STACK = {
    .center_x = 85,
    .center_top = 84,
    .center_size = COVER_FULL_SIZE,
    .side_offset = 77,
    .side_spacing = 30,
    .side_width = 100,
    .side_height = 30,
};

static const CoverFlowLayout LAYOUT = {
    .center_x = 160,
    .center_top = CENTER_TOP,
    .center_size = CENTER_SIZE,
    .side_offset = 89,
    .side_spacing = 46,
    .side_width = 50,
    .side_near_height = 104,
    .side_far_height = 124,
    .side_near_light = 244,
    .side_far_light = 220,
    .fade_start = 2 * COVER_FLOW_ONE,
    .fade_end = 2 * COVER_FLOW_ONE + COVER_FLOW_ONE / 2,
};

static CoverFlowLayout layout_for(const Theme *theme)
{
    CoverFlowLayout layout = LAYOUT;
    layout.center_x = theme->metrics.screen_width / 2;
    layout.center_top += (theme->metrics.screen_height - DESIGN_HEIGHT) / 2;
    return layout;
}

static const char STAR_PREFIX[] = "\xE2\x98\x85 ";
static const Color SHUFFLE_BACKGROUND = COLOR_RGB(44, 46, 58);
static const Color SHUFFLE_MARK = COLOR_RGB(255, 255, 255);

static Color shuffle_pixels[SHUFFLE_SIZE * SHUFFLE_SIZE];
static bool shuffle_drawn;

static int min_of(int first, int second)
{
    return first < second ? first : second;
}

static int max_of(int first, int second)
{
    return first > second ? first : second;
}

CoverFlowOrder cover_flow_order_make(const Library *library)
{
    uint32_t groups = library_music_count(library, LIBRARY_ALBUM_ARTISTS);
    CoverFlowOrder order = {.first_link = 0, .count = 0, .linked = groups > 0};
    uint32_t next = 0;
    for (uint32_t index = 0; index < groups && order.linked; index++) {
        LibraryGroup group;
        if (!library_read_group(library, LIBRARY_ALBUM_ARTISTS, index, &group) ||
            (index > 0 && group.first_link != next)) {
            order.linked = false;
            break;
        }
        order.first_link = index == 0 ? group.first_link : order.first_link;
        next = group.first_link + group.link_count;
    }
    order.count =
        order.linked ? next - order.first_link : library_music_count(library, LIBRARY_ALBUMS);
    return order;
}

bool cover_flow_order_album(const Library *library, CoverFlowOrder order, uint32_t position,
                            uint16_t *album)
{
    if (position >= order.count) {
        return false;
    }
    if (!order.linked) {
        *album = (uint16_t)position;
        return true;
    }
    return library_read_index(library, LIBRARY_LINKS, order.first_link + position, album);
}

bool cover_flow_order_find(const Library *library, CoverFlowOrder order, uint16_t album,
                           uint32_t *position)
{
    LibraryAlbum record;
    LibraryGroup group;
    if (!library_read_album(library, album, &record) || album >= order.count) {
        return false;
    }
    if (!order.linked) {
        *position = album;
        return true;
    }
    if (!library_read_group(library, LIBRARY_ALBUM_ARTISTS, record.album_artist, &group)) {
        return false;
    }
    for (uint32_t link = 0; link < group.link_count; link++) {
        uint16_t value = 0;
        if (library_read_index(library, LIBRARY_LINKS, group.first_link + link, &value) &&
            value == album) {
            *position = group.first_link + link - order.first_link;
            return true;
        }
    }
    return false;
}

static BrowseQuery source_query(CoverFlowSource source)
{
    static const BrowseKind KINDS[COVER_FLOW_SOURCE_COUNT] = {BROWSE_ALL_SONGS, BROWSE_PLAYLISTS,
                                                              BROWSE_ARTISTS,   BROWSE_ALBUMS,
                                                              BROWSE_GENRES,    BROWSE_ALBUMS};
    return browse_root_query(KINDS[source]);
}

static bool is_random(const CoverFlowScreen *flow, int position)
{
    return flow->lead > 0 && position == 0;
}

static int item_index(const CoverFlowScreen *flow, int position)
{
    return position - flow->lead;
}

static uint16_t first_album_of(const Library *library, BrowseItem item)
{
    LibraryGroup group;
    LibraryTrack track;
    uint16_t value = 0;
    if (!library_read_group(library, item.group, item.index, &group) || group.link_count == 0 ||
        !library_read_index(library, LIBRARY_LINKS, group.first_link, &value)) {
        return LIBRARY_NONE;
    }
    if (item.group != LIBRARY_PLAYLISTS) {
        return value;
    }
    return library_read_track(library, value, &track) ? track.album : LIBRARY_NONE;
}

static uint16_t item_album(const CoverFlowScreen *flow, int index)
{
    const Library *library = flow->config.library;
    uint16_t album = LIBRARY_NONE;
    BrowseItem item;
    LibraryTrack track;
    if (index < 0 || index >= flow->item_count) {
        return LIBRARY_NONE;
    }
    if (flow->source == FLOW_SOURCE_ALBUMS) {
        return cover_flow_order_album(library, flow->order, (uint32_t)index, &album) ? album
                                                                                     : LIBRARY_NONE;
    }
    if (flow->source == FLOW_SOURCE_FAVORITES) {
        return flow->favorite_albums[index];
    }
    if (!browse_item(library, source_query(flow->source), (uint32_t)index, &item)) {
        return LIBRARY_NONE;
    }
    if (item.kind == BROWSE_ITEM_TRACK) {
        return library_read_track(library, item.index, &track) ? track.album : LIBRARY_NONE;
    }
    return first_album_of(library, item);
}

static uint16_t album_of(const CoverFlowScreen *flow, int position)
{
    return item_album(flow, item_index(flow, position));
}

static void build_model(CoverFlowScreen *flow)
{
    const Library *library = flow->config.library;
    uint32_t count = 0;
    flow->source = flow->config.settings->cover_flow_source;
    flow->lead = 1;
    flow->favorite_albums = NULL;
    if (flow->source == FLOW_SOURCE_ALBUMS) {
        flow->order = cover_flow_order_make(library);
        count = flow->order.count;
    } else if (flow->source == FLOW_SOURCE_FAVORITES) {
        flow->favorite_albums = browse_pool_favorite_albums(flow->config.browse, &count);
    } else {
        count = browse_count(library, source_query(flow->source));
    }
    flow->item_count = (int)count;
    flow->count = count > 0 ? flow->item_count + flow->lead : 0;
}

static void plot(int x, int y)
{
    for (int row = y - SHUFFLE_STROKE / 2; row < y + SHUFFLE_STROKE / 2; row++) {
        for (int column = x - SHUFFLE_STROKE / 2; column < x + SHUFFLE_STROKE / 2; column++) {
            if (row >= 0 && row < SHUFFLE_SIZE && column >= 0 && column < SHUFFLE_SIZE) {
                shuffle_pixels[row * SHUFFLE_SIZE + column] = SHUFFLE_MARK;
            }
        }
    }
}

static void stroke(int from_x, int from_y, int to_x, int to_y)
{
    int steps = max_of(max_of(to_x - from_x, from_x - to_x), max_of(to_y - from_y, from_y - to_y));
    for (int step = 0; step <= steps; step++) {
        int x = from_x + (to_x - from_x) * step / max_of(steps, 1);
        int y = from_y + (to_y - from_y) * step / max_of(steps, 1);
        plot(x, y);
    }
}

static void draw_shuffle_mark(void)
{
    for (int index = 0; index < SHUFFLE_SIZE * SHUFFLE_SIZE; index++) {
        shuffle_pixels[index] = SHUFFLE_BACKGROUND;
    }
    static const int16_t LINES[][4] = {
        {9, 34, 16, 34},  {16, 34, 30, 14}, {30, 14, 39, 14}, {39, 14, 34, 9},
        {39, 14, 34, 19}, {9, 14, 16, 14},  {16, 14, 22, 23}, {25, 27, 30, 34},
        {30, 34, 39, 34}, {39, 34, 34, 29}, {39, 34, 34, 39},
    };
    for (size_t index = 0; index < sizeof LINES / sizeof LINES[0]; index++) {
        stroke(LINES[index][0], LINES[index][1], LINES[index][2], LINES[index][3]);
    }
    shuffle_drawn = true;
}

static Image shuffle_image(void)
{
    if (!shuffle_drawn) {
        draw_shuffle_mark();
    }
    return (Image){.pixels = shuffle_pixels, .width = SHUFFLE_SIZE, .height = SHUFFLE_SIZE};
}

static int center_of(const CoverFlowScreen *flow)
{
    return (int)((flow->position + COVER_FLOW_ONE / 2) / COVER_FLOW_ONE);
}

static void set_title(CoverFlowScreen *flow, bool starred, uint32_t title)
{
    char text[COVER_FLOW_TEXT_CAPACITY];
    if (!library_read_string(flow->config.library, title, text, sizeof text)) {
        return;
    }
    StringBuilder builder = string_builder_make(flow->title, sizeof flow->title);
    if (starred) {
        string_builder_append(&builder, STAR_PREFIX);
    }
    string_builder_append(&builder, text);
}

static void set_artist(CoverFlowScreen *flow, LibrarySection section, uint16_t index)
{
    LibraryGroup artist;
    if (library_read_group(flow->config.library, section, index, &artist)) {
        library_read_string(flow->config.library, artist.name, flow->artist, sizeof flow->artist);
    }
}

static void load_text(CoverFlowScreen *flow, int index)
{
    const Library *library = flow->config.library;
    uint16_t album_index = item_album(flow, index);
    bool starred = album_index != LIBRARY_NONE &&
                   favorites_store_contains_album(flow->config.favorites, album_index);
    LibraryAlbum album;
    LibraryTrack track;
    LibraryGroup group;
    BrowseItem item;
    flow->title[0] = '\0';
    flow->artist[0] = '\0';
    if (flow->source == FLOW_SOURCE_ALBUMS || flow->source == FLOW_SOURCE_FAVORITES) {
        if (library_read_album(library, album_index, &album)) {
            set_title(flow, starred, album.title);
            set_artist(flow, LIBRARY_ALBUM_ARTISTS, album.album_artist);
        }
    } else if (browse_item(library, source_query(flow->source), (uint32_t)index, &item)) {
        if (item.kind == BROWSE_ITEM_TRACK && library_read_track(library, item.index, &track)) {
            set_title(flow, starred, track.title);
            set_artist(flow, LIBRARY_ARTISTS, track.artist);
        } else if (item.kind != BROWSE_ITEM_TRACK &&
                   library_read_group(library, item.group, item.index, &group)) {
            set_title(flow, false, group.name);
        }
    }
}

static void refresh_text(CoverFlowScreen *flow, bool force)
{
    int center = center_of(flow);
    if (flow->count == 0 || (!force && center == flow->text_position)) {
        return;
    }
    if (is_random(flow, center)) {
        StringBuilder title = string_builder_make(flow->title, sizeof flow->title);
        string_builder_append(&title, i18n_text(STR_MENU_RANDOM));
        StringBuilder hint = string_builder_make(flow->artist, sizeof flow->artist);
        string_builder_append(&hint, i18n_text(STR_MENU_PLAY_ANY_ALBUM));
    } else {
        load_text(flow, item_index(flow, center));
    }
    flow->text_position = center;
    flow->text_changed_ms = flow->now_ms;
}

static bool load_nearest_half(CoverFlowScreen *flow)
{
    int center = center_of(flow);
    for (int distance = 0; distance <= COVER_CACHE_SLOTS / 2; distance++) {
        for (int side = -1; side <= 1; side += 2) {
            int position = center + side * distance;
            if (position >= flow->lead && position < flow->count &&
                cover_cache_load_half(flow->config.covers, position, album_of(flow, position))) {
                return true;
            }
        }
    }
    return false;
}

static void load_covers(CoverFlowScreen *flow)
{
    if (flow->count == 0 || load_nearest_half(flow)) {
        return;
    }
    if (flow->target >= flow->lead && flow->position == (int32_t)flow->target * COVER_FLOW_ONE) {
        cover_cache_load_full(flow->config.covers, album_of(flow, flow->target));
    }
}

static int playing_position(const CoverFlowScreen *flow)
{
    const Library *library = flow->config.library;
    PlayerStatus status = player_status(flow->config.player);
    LibraryTrack track;
    uint32_t found = 0;
    if (!status.has_track || !library_read_track(library, status.track, &track)) {
        return NO_POSITION;
    }
    for (int index = 0; index < flow->item_count; index++) {
        uint16_t value = 0;
        if (flow->source == FLOW_SOURCE_ALL_SONGS &&
            library_read_index(library, LIBRARY_TITLE_ORDER, (uint32_t)index, &value) &&
            value == status.track) {
            return index + flow->lead;
        }
        if (flow->source == FLOW_SOURCE_FAVORITES && flow->favorite_albums[index] == track.album) {
            return index + flow->lead;
        }
    }
    if (flow->source == FLOW_SOURCE_ALBUMS &&
        cover_flow_order_find(library, flow->order, track.album, &found)) {
        return (int)found + flow->lead;
    }
    if (flow->source == FLOW_SOURCE_ARTISTS && track.artist < flow->item_count) {
        return track.artist + flow->lead;
    }
    if (flow->source == FLOW_SOURCE_GENRES && track.genre < flow->item_count) {
        return track.genre + flow->lead;
    }
    return NO_POSITION;
}

static void move_target(CoverFlowScreen *flow, int delta)
{
    flow->target = max_of(0, min_of(flow->count - 1, flow->target + delta));
}

static bool tile_item(const CoverFlowScreen *flow, int index, BrowseQuery *parent, BrowseItem *item)
{
    *parent = source_query(flow->source);
    if (flow->source == FLOW_SOURCE_ALBUMS || flow->source == FLOW_SOURCE_FAVORITES) {
        *item = (BrowseItem){
            .kind = BROWSE_ITEM_ALBUM, .group = LIBRARY_ALBUMS, .index = item_album(flow, index)};
        *parent = browse_root_query(BROWSE_ALBUMS);
        return true;
    }
    return browse_item(flow->config.library, *parent, (uint32_t)index, item);
}

static ScreenAction play_track(CoverFlowScreen *flow, int index)
{
    PlayerListStart start = {.source = source_query(FLOW_SOURCE_ALL_SONGS),
                             .position = (uint32_t)index,
                             .seed = hal_clock_microseconds(),
                             .in_order = false};
    if (!player_play_from(flow->config.player, start)) {
        return screen_action_none();
    }
    return screen_action_push(flow->config.browse->config.now_playing);
}

static ScreenAction play_random(CoverFlowScreen *flow)
{
    Random random = random_seeded(hal_clock_microseconds());
    int pick = (int)random_below(&random, (uint32_t)flow->item_count);
    BrowseQuery parent;
    BrowseQuery child;
    BrowseItem item;
    LibraryGroup group;
    uint16_t album = LIBRARY_NONE;
    flow->target = pick + flow->lead;
    if (flow->source == FLOW_SOURCE_ALL_SONGS) {
        return play_track(flow, pick);
    }
    if (!tile_item(flow, pick, &parent, &item)) {
        return screen_action_none();
    }
    if (flow->source == FLOW_SOURCE_ARTISTS || flow->source == FLOW_SOURCE_GENRES) {
        if (!library_read_group(flow->config.library, item.group, item.index, &group) ||
            group.link_count == 0 ||
            !library_read_index(flow->config.library, LIBRARY_LINKS,
                                group.first_link + random_below(&random, group.link_count),
                                &album)) {
            return screen_action_none();
        }
        item = (BrowseItem){.kind = BROWSE_ITEM_ALBUM, .group = LIBRARY_ALBUMS, .index = album};
        parent = browse_root_query(BROWSE_ALBUMS);
    }
    PlayerListStart start = {.position = 0, .seed = random_next(&random), .in_order = true};
    if (!browse_child(parent, item, &child)) {
        return screen_action_none();
    }
    start.source = child;
    if (!player_play_from(flow->config.player, start)) {
        return screen_action_none();
    }
    return screen_action_push(flow->config.browse->config.now_playing);
}

static ScreenAction open_tile(CoverFlowScreen *flow)
{
    BrowseQuery parent;
    BrowseQuery child;
    BrowseItem item;
    int index = item_index(flow, flow->target);
    if (flow->count == 0) {
        return screen_action_none();
    }
    if (is_random(flow, flow->target)) {
        return play_random(flow);
    }
    if (flow->source == FLOW_SOURCE_ALL_SONGS) {
        return play_track(flow, index);
    }
    if (!tile_item(flow, index, &parent, &item) || !browse_child(parent, item, &child)) {
        return screen_action_none();
    }
    Screen *screen = browse_pool_open(flow->config.browse, 0, child);
    return screen != NULL ? screen_action_push(screen) : screen_action_none();
}

static ScreenAction toggle_favorite(CoverFlowScreen *flow)
{
    bool has_albums = flow->source == FLOW_SOURCE_ALL_SONGS || flow->source == FLOW_SOURCE_ALBUMS ||
                      flow->source == FLOW_SOURCE_FAVORITES;
    uint16_t album = album_of(flow, flow->target);
    if (flow->count == 0 || !has_albums || album == LIBRARY_NONE) {
        return screen_action_none();
    }
    FavoriteResult result = favorites_store_toggle_album(flow->config.favorites, album);
    toast_show(flow->config.toast, favorites_store_message(result), flow->now_ms);
    if (flow->source == FLOW_SOURCE_FAVORITES) {
        build_model(flow);
        flow->target = max_of(0, min_of(flow->count - 1, flow->target));
        flow->position = (int32_t)flow->target * COVER_FLOW_ONE;
    }
    refresh_text(flow, true);
    return screen_action_none();
}

static ScreenAction handle_key(void *context, KeyEvent event, uint32_t now_ms)
{
    CoverFlowScreen *flow = context;
    flow->now_ms = now_ms;
    switch (navigation_from_key(event).intent) {
    case NAVIGATION_PREVIOUS:
        move_target(flow, -1);
        return screen_action_none();
    case NAVIGATION_NEXT:
        move_target(flow, 1);
        return screen_action_none();
    case NAVIGATION_SELECT:
        return open_tile(flow);
    case NAVIGATION_OPTIONS:
        return toggle_favorite(flow);
    case NAVIGATION_BACK:
        return screen_action_pop();
    case NAVIGATION_HOME:
        return screen_action_pop_to_root();
    case NAVIGATION_NONE:
        return screen_action_none();
    }
    return screen_action_none();
}

static void enter(void *context, uint32_t now_ms)
{
    CoverFlowScreen *flow = context;
    if (flow->source != flow->config.settings->cover_flow_source) {
        flow->positioned = false;
    }
    build_model(flow);
    if (!flow->positioned) {
        int playing = playing_position(flow);
        flow->target = playing != NO_POSITION ? playing : min_of(flow->lead, flow->count - 1);
        flow->positioned = true;
    }
    flow->target = max_of(0, min_of(flow->count - 1, flow->target));
    flow->position = (int32_t)flow->target * COVER_FLOW_ONE;
    flow->last_ms = now_ms;
    flow->now_ms = now_ms;
    refresh_text(flow, true);
}

static void update(void *context, uint32_t now_ms)
{
    CoverFlowScreen *flow = context;
    int32_t target = (int32_t)flow->target * COVER_FLOW_ONE;
    flow->position = cover_flow_approach(flow->position, target, now_ms - flow->last_ms);
    flow->last_ms = now_ms;
    flow->now_ms = now_ms;
    load_covers(flow);
    refresh_text(flow, false);
}

static bool cover_image(const CoverFlowScreen *flow, int position, Image *image)
{
    if (is_random(flow, position)) {
        *image = shuffle_image();
        return true;
    }
    uint16_t album = album_of(flow, position);
    return cover_cache_full(flow->config.covers, album, image) == COVER_LOADED ||
           cover_cache_half(flow->config.covers, position, album, image) == COVER_LOADED;
}

static int corner_radius(int32_t relative)
{
    int32_t distance = relative < 0 ? -relative : relative;
    distance = distance > COVER_FLOW_ONE ? COVER_FLOW_ONE : distance;
    int center = image_cover_radius(CENTER_SIZE);
    int side = center * SIDE_RADIUS_PERCENT / 100;
    return center - (center - side) * distance / COVER_FLOW_ONE;
}

static void draw_cover(const CoverFlowScreen *flow, Canvas *canvas, int position)
{
    int32_t relative = (int32_t)position * COVER_FLOW_ONE - flow->position;
    bool stacked = theme_is_portrait(flow->config.theme);
    const CoverFlowLayout layout = layout_for(flow->config.theme);
    Quad quad =
        stacked ? cover_flow_stacked_quad(&STACK, relative) : cover_flow_quad(&layout, relative);
    QuadLight light = cover_flow_light(&layout, relative);
    if (light.left == 0 && light.right == 0) {
        return;
    }
    quad.radius = corner_radius(relative);
    if (stacked) {
        uint16_t near = light.left > light.right ? light.left : light.right;
        light = (QuadLight){near, near};
    }
    Image image;
    if (cover_image(flow, position, &image)) {
        uint32_t started_us = hal_clock_microseconds();
        if (!stacked && relative == 0) {
            Rect area = {quad.left, quad.left_top, quad.width, quad.left_height};
            image_draw_cover(canvas, image, area, IMAGE_BRIGHTNESS_FULL,
                             flow->config.theme->colors.background);
        } else {
            image_draw_quad_lit(canvas, image, quad, light);
        }
        draw_profile_add(DRAW_PART_COVERS, hal_clock_microseconds() - started_us);
    } else {
        image_fill_quad(canvas, quad, flow->config.theme->colors.divider);
    }
}

static void draw_line(const CoverFlowScreen *flow, Canvas *canvas, Label label, TextStyle style)
{
    int width = text_width(style.font, label.text);
    if (width <= label.area.width) {
        label_draw(canvas, style,
                   (Label){label_centered_area(style.font, label.area, label.text), label.text});
        return;
    }
    MarqueeTiming timing = flow->config.theme->marquee;
    int offset =
        marquee_offset(timing, width, label.area.width, flow->now_ms - flow->text_changed_ms);
    label_draw_scrolling(canvas, style, label, (Marquee){.offset = offset, .gap = timing.gap_px});
}

static void draw_text(const CoverFlowScreen *flow, Canvas *canvas)
{
    const Theme *theme = flow->config.theme;
    int padding = theme->metrics.padding;
    int width = theme->metrics.screen_width - 2 * padding;
    TextStyle title = {.font = theme->fonts.title, .color = theme->colors.text};
    TextStyle artist = {.font = theme->fonts.title, .color = theme->colors.text_secondary};
    bool stacked = theme_is_portrait(theme);
    int shift = (theme->metrics.screen_height - DESIGN_HEIGHT) / 2;
    int title_top = stacked ? STACK_TITLE_TOP : TITLE_TOP + shift;
    int artist_top = stacked ? STACK_ARTIST_TOP : ARTIST_TOP + shift;
    draw_line(flow, canvas, (Label){{padding, title_top, width, LINE_HEIGHT}, flow->title}, title);
    draw_line(flow, canvas, (Label){{padding, artist_top, width, LINE_HEIGHT}, flow->artist},
              artist);
}

static void draw_empty(const Theme *theme, Canvas *canvas)
{
    TextStyle style = {.font = theme->fonts.body, .color = theme->colors.text_secondary};
    Rect screen = {0, 0, theme->metrics.screen_width, theme->metrics.screen_height};
    const char *message = i18n_text(STR_MENU_NOTHING_HERE);
    label_draw(canvas, style, (Label){label_centered_area(style.font, screen, message), message});
}

static void draw_backdrop(const Theme *theme, Canvas *canvas)
{
    canvas_fill_rect(canvas,
                     (Rect){0, 0, theme->metrics.screen_width, theme->metrics.screen_height},
                     theme->colors.background);
}

static void draw(void *context, Canvas *canvas)
{
    const CoverFlowScreen *flow = context;
    uint32_t backdrop_started_us = hal_clock_microseconds();
    draw_backdrop(flow->config.theme, canvas);
    draw_profile_add(DRAW_PART_BACKDROP, hal_clock_microseconds() - backdrop_started_us);
    if (flow->count == 0) {
        draw_empty(flow->config.theme, canvas);
        return;
    }
    int order[COVER_FLOW_MAX_VISIBLE];
    int visible = cover_flow_draw_order(flow->position, flow->count, order);
    for (int index = 0; index < visible; index++) {
        draw_cover(flow, canvas, order[index]);
    }
    uint32_t text_started_us = hal_clock_microseconds();
    draw_text(flow, canvas);
    draw_profile_add(DRAW_PART_TEXT, hal_clock_microseconds() - text_started_us);
}

Screen *cover_flow_screen_init(CoverFlowScreen *flow, CoverFlowConfig config)
{
    flow->config = config;
    build_model(flow);
    flow->target = 0;
    flow->position = 0;
    flow->positioned = false;
    flow->text_position = NO_POSITION;
    flow->title[0] = '\0';
    flow->artist[0] = '\0';
    flow->screen = (Screen){
        .title = i18n_text(STR_MENU_COVER_FLOW),
        .context = flow,
        .full_screen = true,
        .paints_every_pixel = true,
        .enter = enter,
        .handle_key = handle_key,
        .update = update,
        .draw = draw,
    };
    return &flow->screen;
}