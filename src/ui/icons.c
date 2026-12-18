#include "ui/icons.h"

#include "gfx/asset_pack.h"
#include "ui/fade.h"

void icon_draw(Canvas *canvas, uint32_t asset, Rect area, Color color)
{
    int width;
    int height;
    if (asset_pack_size(asset, &width, &height)) {
        Point origin = {area.x + (area.width - width) / 2, area.y + (area.height - height) / 2};
        asset_pack_draw(canvas, asset, origin, color, FADE_OPAQUE);
    }
}
