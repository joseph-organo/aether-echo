#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "gfx/asset_pack.h"
#include "gfx/color.h"

enum {
    FIXTURE_COLOR_ASSET = 0,
    FIXTURE_ALPHA_ASSET = 1,
    FIXTURE_WIDE_ASSET = 2,
    FIXTURE_COLOR_WIDTH = 4,
    FIXTURE_COLOR_HEIGHT = 3,
    FIXTURE_ALPHA_WIDTH = 3,
    FIXTURE_WIDE_WIDTH = 70,
    FIXTURE_WIDE_START = 3,
    FIXTURE_WIDE_COUNT = 67,
    FIXTURE_WIDE_GAP = 33
};

#define FIXTURE_RED COLOR_RGB(248, 0, 0)
#define FIXTURE_GREEN COLOR_RGB(0, 252, 0)
#define FIXTURE_BLUE COLOR_RGB(0, 0, 248)

AssetReader asset_fixture_reader(void);
void asset_fixture_corrupt(uint32_t offset, uint8_t value);
void asset_fixture_reset(void);
uint32_t asset_fixture_reads(void);
void asset_fixture_fail(bool failing);
bool asset_fixture_attach_committed(void);
