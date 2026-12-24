#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "cover_cache.h"
#include "gfx/canvas.h"
#include "library_store.h"
#include "player.h"
#include "ui/theme.h"

enum {
    HOME_ART_WIDTH = 194,
    HOME_ART_MIN_HEIGHT = 170,
    HOME_ART_COVER_SIZE = 170,
    HOME_ART_CYCLE_MS = 5000,
    HOME_CARD_HEIGHT = 134,
    HOME_CARD_TEXT_CAPACITY = 64
};

typedef struct HomeArt {
    CoverCache *covers;
    const LibraryStore *store;
    Player *player;
    const Theme *theme;
    bool cycling;
    bool has_album;
    uint16_t album;
    uint32_t next_change_ms;
    bool has_text;
    uint16_t text_track;
    uint32_t position_ms;
    uint32_t duration_ms;
    char title[HOME_CARD_TEXT_CAPACITY];
    char artist[HOME_CARD_TEXT_CAPACITY];
} HomeArt;

void home_art_init(HomeArt *art, CoverCache *covers, const LibraryStore *store, Player *player,
                   const Theme *theme);
void home_art_update(void *context, uint32_t now_ms);
void home_art_draw(void *context, Canvas *canvas, Rect area);
void home_art_draw_card(void *context, Canvas *canvas, Rect area, bool selected);
