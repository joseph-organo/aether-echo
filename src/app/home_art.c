#include "home_art.h"

#include "gfx/asset_pack.h"
#include "gfx/image.h"
#include "ui/asset_ids.h"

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

void home_art_update(void *context, uint32_t now_ms)
{
    HomeArt *art = context;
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
    image_draw_smooth(canvas, cover, target, IMAGE_BRIGHTNESS_FULL);
    canvas_round_corners(canvas, target, HOME_ART_CORNER_RADIUS, background);
}
