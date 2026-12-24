#include "home_art.h"

#include "core/format.h"
#include "core/i18n.h"
#include "core/string_builder.h"
#include "gfx/asset_pack.h"
#include "gfx/image.h"
#include "ui/asset_ids.h"
#include "ui/label.h"

enum {
    CARD_LABEL_HEIGHT = 18,
    CARD_BOX_HEIGHT = 108,
    CARD_MARGIN = 6,
    CARD_PADDING = 8,
    CARD_RADIUS = 10,
    CARD_COVER_SIZE = 64,
    CARD_TITLE_TOP = 14,
    CARD_ARTIST_TOP = 36,
    CARD_TIME_TOP = 54,
    CARD_LINE_HEIGHT = 20,
    CARD_SMALL_HEIGHT = 16,
    CARD_PROGRESS_TOP = 90,
    CARD_PROGRESS_HEIGHT = 3,
    CARD_TIMES_CAPACITY = 32,
    CARD_TIME_CAPACITY = 12
};

void home_art_init(HomeArt *art, CoverCache *covers, const LibraryStore *store, Player *player,
                   const Theme *theme)
{
    *art = (HomeArt){.covers = covers, .store = store, .player = player, .theme = theme};
}

static uint32_t album_count(const HomeArt *art)
{
    return art->store->available ? library_music_count(&art->store->library, LIBRARY_ALBUMS) : 0;
}

static bool playing_album(const HomeArt *art, uint16_t *album)
{
    PlayerStatus status = player_status(art->player);
    LibraryTrack track;
    if (!status.has_track || !library_read_track(&art->store->library, status.track, &track)) {
        return false;
    }
    *album = track.album;
    return true;
}

static bool cover_missing(const HomeArt *art, uint16_t album)
{
    Image ignored;
    cover_cache_load_full(art->covers, album);
    return cover_cache_full(art->covers, album, &ignored) == COVER_MISSING;
}

static void show_next_with_a_cover(HomeArt *art, uint32_t count)
{
    for (uint32_t tried = 0; tried < count; tried++) {
        art->album = (uint16_t)((art->album + 1) % count);
        if (!cover_missing(art, art->album)) {
            return;
        }
    }
}

static void cycle(HomeArt *art, uint32_t count, uint32_t now_ms)
{
    if (!art->cycling) {
        art->cycling = true;
        art->album = (uint16_t)(count - 1);
        show_next_with_a_cover(art, count);
        art->next_change_ms = now_ms + HOME_ART_CYCLE_MS;
        return;
    }
    if ((int32_t)(now_ms - art->next_change_ms) >= 0) {
        show_next_with_a_cover(art, count);
        art->next_change_ms = now_ms + HOME_ART_CYCLE_MS;
    }
}

static void follow_track(HomeArt *art)
{
    PlayerStatus status = player_status(art->player);
    art->position_ms = status.position_ms;
    art->duration_ms = status.duration_ms;
    if (!status.has_track || !art->store->available ||
        (art->has_text && art->text_track == status.track)) {
        return;
    }
    const Library *library = &art->store->library;
    LibraryTrack track;
    LibraryGroup artist;
    art->title[0] = '\0';
    art->artist[0] = '\0';
    art->has_text = library_read_track(library, status.track, &track);
    if (!art->has_text) {
        return;
    }
    art->text_track = status.track;
    library_read_string(library, track.title, art->title, HOME_CARD_TEXT_CAPACITY);
    if (library_read_group(library, LIBRARY_ARTISTS, track.artist, &artist)) {
        library_read_string(library, artist.name, art->artist, HOME_CARD_TEXT_CAPACITY);
    }
}

void home_art_update(void *context, uint32_t now_ms)
{
    HomeArt *art = context;
    follow_track(art);
    uint32_t count = album_count(art);
    art->has_album = count > 0;
    if (!art->has_album) {
        return;
    }
    uint16_t album;
    if (playing_album(art, &album)) {
        art->cycling = false;
        art->album = album;
    } else {
        cycle(art, count, now_ms);
    }
    cover_cache_load_full(art->covers, art->album);
}

static void draw_logo(Canvas *canvas, Rect area)
{
    int width = 0;
    int height = 0;
    if (asset_pack_size(ASSET_LOGO_SMALL, &width, &height)) {
        Point origin = {area.x + (area.width - width) / 2, area.y + (area.height - height) / 2};
        asset_pack_draw(canvas, ASSET_LOGO_SMALL, origin, 0, UINT8_MAX);
    }
}

void home_art_draw(void *context, Canvas *canvas, Rect area)
{
    const HomeArt *art = context;
    Color background = art->theme->colors.background;
    canvas_fill_rect(canvas, area, background);
    Image cover;
    CoverState state = COVER_MISSING;
    if (art->has_album) {
        state = cover_cache_full(art->covers, art->album, &cover);
    }
    if (state == COVER_MISSING) {
        draw_logo(canvas, area);
    }
    if (state != COVER_LOADED) {
        return;
    }
    int size = HOME_ART_COVER_SIZE;
    Rect target = {area.x + (area.width - size) / 2, area.y + (area.height - size) / 2, size, size};
    image_draw_cover(canvas, cover, target, IMAGE_BRIGHTNESS_FULL, background);
}

static void card_line(Canvas *canvas, const Font *font, Color color, Rect area, const char *text)
{
    label_draw(canvas, (TextStyle){.font = font, .color = color},
               (Label){.area = area, .text = text});
}

static void card_times(const HomeArt *art, char *text, size_t capacity)
{
    char elapsed[CARD_TIME_CAPACITY];
    char total[CARD_TIME_CAPACITY];
    format_duration(art->position_ms, elapsed, sizeof elapsed);
    format_duration(art->duration_ms, total, sizeof total);
    StringBuilder builder = string_builder_make(text, capacity);
    string_builder_append(&builder, elapsed);
    string_builder_append(&builder, " / ");
    string_builder_append(&builder, total);
}

void home_art_draw_card(void *context, Canvas *canvas, Rect area, bool selected)
{
    const HomeArt *art = context;
    const Theme *theme = art->theme;
    Rect label = {area.x + theme->metrics.padding, area.y, area.width - 2 * theme->metrics.padding,
                  CARD_SMALL_HEIGHT};
    card_line(canvas, theme->fonts.small, theme->colors.text_tertiary, label,
              i18n_text(STR_MENU_NOW_PLAYING));
    Rect box = {area.x + CARD_MARGIN, area.y + CARD_LABEL_HEIGHT, area.width - 2 * CARD_MARGIN,
                CARD_BOX_HEIGHT};
    Color fill = selected ? theme->colors.row_highlight : theme->colors.header_background;
    canvas_fill_round_rect(canvas, box, CARD_RADIUS, fill);
    Rect cover_area = {box.x + CARD_PADDING, box.y + CARD_PADDING + 4, CARD_COVER_SIZE,
                       CARD_COVER_SIZE};
    Image cover;
    if (art->has_album && cover_cache_full(art->covers, art->album, &cover) == COVER_LOADED) {
        image_draw_cover(canvas, cover, cover_area, IMAGE_BRIGHTNESS_FULL, fill);
    } else {
        canvas_fill_round_rect(canvas, cover_area, CARD_PADDING, theme->colors.divider);
    }
    int left = cover_area.x + cover_area.width + CARD_PADDING;
    int width = box.x + box.width - left - CARD_PADDING;
    card_line(canvas, theme->fonts.body, theme->colors.text,
              (Rect){left, box.y + CARD_TITLE_TOP, width, CARD_LINE_HEIGHT}, art->title);
    card_line(canvas, theme->fonts.small, theme->colors.text_secondary,
              (Rect){left, box.y + CARD_ARTIST_TOP, width, CARD_SMALL_HEIGHT}, art->artist);
    char times[CARD_TIMES_CAPACITY];
    card_times(art, times, sizeof times);
    card_line(canvas, theme->fonts.small, theme->colors.text_tertiary,
              (Rect){left, box.y + CARD_TIME_TOP, width, CARD_SMALL_HEIGHT}, times);
    Rect bar = {box.x + CARD_PADDING, box.y + CARD_PROGRESS_TOP, box.width - 2 * CARD_PADDING,
                CARD_PROGRESS_HEIGHT};
    canvas_fill_rect(canvas, bar, theme->colors.divider);
    if (art->duration_ms > 0) {
        uint32_t position = art->position_ms < art->duration_ms ? art->position_ms
                                                                : art->duration_ms;
        int filled = (int)((uint64_t)position * (uint32_t)bar.width / art->duration_ms);
        canvas_fill_rect(canvas, (Rect){bar.x, bar.y, filled, bar.height}, theme->colors.text);
    }
}
