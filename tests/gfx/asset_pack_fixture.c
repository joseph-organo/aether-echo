#include "asset_pack_fixture.h"

#include <stddef.h>
#include <stdio.h>

enum {
    CAPACITY = 512,
    ASSETS = 3
};

typedef struct Image {
    size_t start;
    size_t rows;
} Image;

static uint8_t bytes[CAPACITY];
static size_t at;
static size_t size;
static uint32_t reads;
static bool failing;
static bool built;

#ifdef ECHO_ASSET_PACK_PATH
enum {
    COMMITTED_CAPACITY = 0x30000
};

static uint8_t committed[COMMITTED_CAPACITY];
static size_t committed_size;

static bool read_committed(void *context, uint32_t offset, void *buffer, uint32_t length)
{
    (void)context;
    if (offset > committed_size || length > committed_size - offset) {
        return false;
    }
    uint8_t *out = buffer;
    for (uint32_t index = 0; index < length; index++) {
        out[index] = committed[offset + index];
    }
    return true;
}

bool asset_fixture_attach_committed(void)
{
    if (committed_size == 0) {
        FILE *file = fopen(ECHO_ASSET_PACK_PATH, "rb");
        if (file == NULL) {
            return false;
        }
        committed_size = fread(committed, 1, sizeof committed, file);
        fclose(file);
    }
    return asset_pack_attach((AssetReader){read_committed, NULL});
}
#else
bool asset_fixture_attach_committed(void)
{
    return false;
}
#endif

static void put8(uint8_t value)
{
    bytes[at++] = value;
}

static void put16(uint32_t value)
{
    put8((uint8_t)value);
    put8((uint8_t)(value >> 8));
}

static void put32_at(size_t where, uint32_t value)
{
    for (int index = 0; index < 4; index++) {
        bytes[where + (size_t)index] = (uint8_t)(value >> (8 * index));
    }
}

static Image begin_image(int height)
{
    Image image = {at, 0};
    at += 4u * (size_t)height;
    return image;
}

static void begin_row(Image *image, int first, int count)
{
    put32_at(image->start + 4 * image->rows, (uint32_t)(at - image->start));
    image->rows++;
    put16((uint32_t)first);
    put16((uint32_t)count);
}

static void put_alphas(const uint8_t *alphas, int count)
{
    for (int index = 0; index < count; index += 2) {
        uint8_t high = index + 1 < count ? alphas[index + 1] : 0;
        put8((uint8_t)(alphas[index] | high << 4));
    }
}

static void build_color_asset(void)
{
    static const uint8_t first_alphas[2] = {15, 8};
    static const uint8_t last_alphas[4] = {15, 15, 15, 1};
    Image image = begin_image(FIXTURE_COLOR_HEIGHT);
    begin_row(&image, 1, 2);
    put16(FIXTURE_RED);
    put16(FIXTURE_GREEN);
    put_alphas(first_alphas, 2);
    begin_row(&image, 0, 0);
    begin_row(&image, 0, 4);
    for (int index = 0; index < 4; index++) {
        put16(FIXTURE_BLUE);
    }
    put_alphas(last_alphas, 4);
}

static void build_alpha_asset(void)
{
    static const uint8_t alphas[3] = {15, 8, 0};
    Image image = begin_image(1);
    begin_row(&image, 0, 3);
    put_alphas(alphas, 3);
}

static void build_wide_asset(void)
{
    uint8_t alphas[FIXTURE_WIDE_COUNT];
    Image image = begin_image(1);
    begin_row(&image, FIXTURE_WIDE_START, FIXTURE_WIDE_COUNT);
    for (int index = 0; index < FIXTURE_WIDE_COUNT; index++) {
        put16(index % 2 == 0 ? FIXTURE_RED : FIXTURE_GREEN);
        alphas[index] = index == FIXTURE_WIDE_GAP ? 0 : 15;
    }
    put_alphas(alphas, FIXTURE_WIDE_COUNT);
}

static void build(void)
{
    static const struct {
        uint8_t kind;
        uint16_t width;
        uint16_t height;
        void (*make)(void);
    } assets[ASSETS] = {
        {ASSET_PACK_KIND_COLOR, FIXTURE_COLOR_WIDTH, FIXTURE_COLOR_HEIGHT, build_color_asset},
        {ASSET_PACK_KIND_ALPHA, FIXTURE_ALPHA_WIDTH, 1, build_alpha_asset},
        {ASSET_PACK_KIND_COLOR, FIXTURE_WIDE_WIDTH, 1, build_wide_asset},
    };
    at = ASSET_PACK_HEADER_BYTES + ASSETS * ASSET_PACK_ENTRY_BYTES;
    for (size_t index = 0; index < ASSETS; index++) {
        size_t entry = ASSET_PACK_HEADER_BYTES + index * ASSET_PACK_ENTRY_BYTES;
        put32_at(entry, (uint32_t)at);
        bytes[entry + 4] = (uint8_t)assets[index].width;
        bytes[entry + 5] = (uint8_t)(assets[index].width >> 8);
        bytes[entry + 6] = (uint8_t)assets[index].height;
        bytes[entry + 7] = (uint8_t)(assets[index].height >> 8);
        bytes[entry + 8] = assets[index].kind;
        assets[index].make();
    }
    size = at;
    bytes[0] = 'E';
    bytes[1] = 'A';
    bytes[2] = 'P';
    bytes[3] = 'K';
    bytes[4] = ASSET_PACK_VERSION;
    bytes[5] = ASSETS;
    put32_at(8, (uint32_t)size);
    built = true;
}

static bool read(void *context, uint32_t offset, void *buffer, uint32_t length)
{
    (void)context;
    reads++;
    if (failing || offset > size || length > size - offset) {
        return false;
    }
    uint8_t *out = buffer;
    for (uint32_t index = 0; index < length; index++) {
        out[index] = bytes[offset + index];
    }
    return true;
}

AssetReader asset_fixture_reader(void)
{
    if (!built) {
        build();
    }
    return (AssetReader){read, NULL};
}

void asset_fixture_corrupt(uint32_t offset, uint8_t value)
{
    asset_fixture_reader();
    bytes[offset] = value;
}

void asset_fixture_reset(void)
{
    built = false;
    failing = false;
    reads = 0;
    at = 0;
}

uint32_t asset_fixture_reads(void)
{
    return reads;
}

void asset_fixture_fail(bool fail)
{
    failing = fail;
}
