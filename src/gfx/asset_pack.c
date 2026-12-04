#include "gfx/asset_pack.h"

#include <stddef.h>

enum {
    CHUNK = 32,
    ALPHA_MAX = 15
};

typedef struct Asset {
    uint32_t offset;
    int width;
    int height;
    uint8_t kind;
} Asset;

static const uint8_t MAGIC[4] = {'E', 'A', 'P', 'K'};

static AssetReader source;
static uint32_t asset_count;

static uint32_t le16(const uint8_t *bytes)
{
    return (uint32_t)bytes[0] | (uint32_t)bytes[1] << 8;
}

static uint32_t le32(const uint8_t *bytes)
{
    return le16(bytes) | le16(bytes + 2) << 16;
}

static bool fetch(uint32_t offset, void *buffer, uint32_t length)
{
    return source.read != NULL && source.read(source.context, offset, buffer, length);
}

bool asset_pack_attach(AssetReader reader)
{
    uint8_t header[ASSET_PACK_HEADER_BYTES];
    asset_pack_detach();
    source = reader;
    if (!fetch(0, header, sizeof header) || header[4] != ASSET_PACK_VERSION) {
        asset_pack_detach();
        return false;
    }
    for (int index = 0; index < 4; index++) {
        if (header[index] != MAGIC[index]) {
            asset_pack_detach();
            return false;
        }
    }
    asset_count = header[5];
    return true;
}

void asset_pack_detach(void)
{
    source = (AssetReader){NULL, NULL};
    asset_count = 0;
}

static bool find(uint32_t id, Asset *asset)
{
    uint8_t bytes[ASSET_PACK_ENTRY_BYTES];
    if (id >= asset_count ||
        !fetch(ASSET_PACK_HEADER_BYTES + id * ASSET_PACK_ENTRY_BYTES, bytes, sizeof bytes)) {
        return false;
    }
    *asset = (Asset){le32(bytes), (int)le16(bytes + 4), (int)le16(bytes + 6), bytes[8]};
    return true;
}

bool asset_pack_size(uint32_t id, int *width, int *height)
{
    Asset asset;
    if (!find(id, &asset)) {
        return false;
    }
    *width = asset.width;
    *height = asset.height;
    return true;
}

static void draw_row(Canvas *canvas, const Asset *asset, int row, Point origin, Color tint,
                     unsigned alpha)
{
    uint8_t head[4];
    if (!fetch(asset->offset + 4u * (uint32_t)row, head, 4)) {
        return;
    }
    uint32_t at = asset->offset + le32(head);
    if (!fetch(at, head, 4)) {
        return;
    }
    int left = origin.x + (int)le16(head);
    int count = (int)le16(head + 2);
    bool colored = asset->kind == ASSET_PACK_KIND_COLOR;
    uint32_t colors_at = at + 4;
    uint32_t alphas_at = colors_at + (colored ? 2u * (uint32_t)count : 0u);
    for (int done = 0; done < count; done += CHUNK) {
        int span = count - done < CHUNK ? count - done : CHUNK;
        int x = left + done;
        if (x + span <= canvas->clip.x || x >= canvas->clip.x + canvas->clip.width) {
            continue;
        }
        uint8_t colors[2 * CHUNK];
        uint8_t alphas[CHUNK / 2];
        if ((colored && !fetch(colors_at + 2u * (uint32_t)done, colors, 2u * (uint32_t)span)) ||
            !fetch(alphas_at + (uint32_t)done / 2, alphas, ((uint32_t)span + 1) / 2)) {
            return;
        }
        for (int index = 0; index < span; index++) {
            unsigned level = (alphas[index / 2] >> (4 * (index & 1))) & ALPHA_MAX;
            level = (level * alpha + ALPHA_MAX / 2) / ALPHA_MAX;
            if (level != 0) {
                Color color = colored ? (Color)le16(colors + 2 * index) : tint;
                canvas_blend_pixel(canvas, (Point){x + index, origin.y + row}, color,
                                   (uint8_t)level);
            }
        }
    }
}

bool asset_pack_draw(Canvas *canvas, uint32_t id, Point origin, Color tint, uint8_t alpha)
{
    Asset asset;
    if (!find(id, &asset)) {
        return false;
    }
    int first = origin.y > canvas->clip.y ? origin.y : canvas->clip.y;
    int end = origin.y + asset.height;
    int clip_end = canvas->clip.y + canvas->clip.height;
    for (int y = first; y < (end < clip_end ? end : clip_end); y++) {
        draw_row(canvas, &asset, y - origin.y, origin, tint, alpha);
    }
    return true;
}
