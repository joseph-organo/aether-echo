#pragma once

#include <stdint.h>

#include "gfx/canvas.h"

void icon_draw(Canvas *canvas, uint32_t asset, Rect area, Color color);
void icon_draw_bluetooth(Canvas *canvas, Rect area, Color color);
