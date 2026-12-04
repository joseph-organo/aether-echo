#include "ui/logo.h"

#include "gfx/asset_pack.h"
#include "ui/asset_ids.h"
#include "ui/fade.h"

enum {
    LIFT = 8,
    RISE_MS = 700,
    FALL_MS = 150
};

uint8_t logo_boot_level(uint32_t elapsed_ms, uint32_t total_ms)
{
    if (elapsed_ms >= total_ms) {
        return 0;
    }
    if (total_ms - elapsed_ms < FALL_MS) {
        return (uint8_t)(FADE_OPAQUE * (total_ms - elapsed_ms) / FALL_MS);
    }
    return elapsed_ms >= RISE_MS ? FADE_OPAQUE : (uint8_t)(FADE_OPAQUE * elapsed_ms / RISE_MS);
}

void logo_draw(Canvas *canvas, const Theme *theme, uint8_t level)
{
    int width;
    int height;
    canvas_clear(canvas, theme->colors.background);
    if (level == 0 || !asset_pack_size(ASSET_LOGO, &width, &height)) {
        return;
    }
    Point origin = {(theme->metrics.screen_width - width) / 2,
                    (theme->metrics.screen_height - height) / 2 - LIFT};
    asset_pack_draw(canvas, ASSET_LOGO, origin, 0, level);
}
