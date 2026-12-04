#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "gfx/canvas.h"

enum {
    ASSET_PACK_VERSION = 1,
    ASSET_PACK_HEADER_BYTES = 16,
    ASSET_PACK_ENTRY_BYTES = 12,
    ASSET_PACK_KIND_COLOR = 0,
    ASSET_PACK_KIND_ALPHA = 1
};

typedef struct AssetReader {
    bool (*read)(void *context, uint32_t offset, void *buffer, uint32_t length);
    void *context;
} AssetReader;

bool asset_pack_attach(AssetReader reader);
void asset_pack_detach(void);
bool asset_pack_size(uint32_t asset, int *width, int *height);
bool asset_pack_draw(Canvas *canvas, uint32_t asset, Point origin, Color tint, uint8_t alpha);
