#pragma once

#include <stdint.h>

#include "gfx/canvas.h"
#include "ui/theme.h"

uint8_t logo_boot_level(uint32_t elapsed_ms, uint32_t total_ms);
void logo_draw(Canvas *canvas, const Theme *theme, uint8_t level);
