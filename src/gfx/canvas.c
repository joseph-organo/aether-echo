#include "gfx/canvas.h"

enum {
    FILL_UNROLL = 4
};

static Color *pixel_address(const Canvas *canvas, int x, int y)
{
    int column = x - canvas->bounds.x;
    int row = y - canvas->bounds.y;
    return &canvas->pixels[row * canvas->bounds.width + column];
}

static bool contains(Rect area, Point point)
{
    Rect single = {point.x, point.y, 1, 1};
    return !rect_is_empty(rect_intersection(area, single));
}

Canvas canvas_make(Color *pixels, Rect bounds)
{
    return (Canvas){.pixels = pixels, .bounds = bounds, .clip = bounds};
}

Canvas canvas_clipped(const Canvas *canvas, Rect area)
{
    Canvas clipped = *canvas;
    clipped.clip = rect_intersection(canvas->clip, area);
    return clipped;
}

void canvas_clear(Canvas *canvas, Color color)
{
    canvas_fill_rect(canvas, canvas->clip, color);
}

static void fill_span(Color *row, int count, Color color)
{
    for (; count >= FILL_UNROLL; count -= FILL_UNROLL, row += FILL_UNROLL) {
        row[0] = color;
        row[1] = color;
        row[2] = color;
        row[3] = color;
    }
    for (; count > 0; count--) {
        *row++ = color;
    }
}

void canvas_fill_rect(Canvas *canvas, Rect area, Color color)
{
    Rect visible = rect_intersection(canvas->clip, area);
    if (rect_is_empty(visible)) {
        return;
    }
    for (int y = visible.y; y < visible.y + visible.height; y++) {
        fill_span(pixel_address(canvas, visible.x, y), visible.width, color);
    }
}

static unsigned square_root(unsigned value)
{
    unsigned root = 0;
    unsigned bit = 1u << 30;
    while (bit > value) {
        bit >>= 2;
    }
    while (bit != 0) {
        if (value >= root + bit) {
            value -= root + bit;
            root = (root >> 1) + bit;
        } else {
            root >>= 1;
        }
        bit >>= 2;
    }
    return root;
}

static int corner_edge(int radius, int row)
{
    int span = radius * 16;
    int offset = span - row * 16 - 8;
    return span - (int)square_root((unsigned)(span * span - offset * offset));
}

void canvas_fill_round_rect(Canvas *canvas, Rect area, int radius, Color color)
{
    int limit = (area.width < area.height ? area.width : area.height) / 2;
    radius = radius > limit ? limit : (radius < 0 ? 0 : radius);
    canvas_fill_rect(canvas, (Rect){area.x, area.y + radius, area.width, area.height - 2 * radius},
                     color);
    for (int row = 0; row < radius; row++) {
        int edge = corner_edge(radius, row);
        int first = edge / 16;
        int covered = 16 * (first + 1) - edge;
        uint8_t alpha = (uint8_t)(covered - covered / 16);
        int top = area.y + row;
        int bottom = area.y + area.height - 1 - row;
        int right = area.x + area.width - 1 - first;
        Rect span = {area.x + first + 1, top, area.width - 2 * (first + 1), 1};
        canvas_fill_rect(canvas, span, color);
        span.y = bottom;
        canvas_fill_rect(canvas, span, color);
        canvas_blend_pixel(canvas, (Point){area.x + first, top}, color, alpha);
        canvas_blend_pixel(canvas, (Point){right, top}, color, alpha);
        canvas_blend_pixel(canvas, (Point){area.x + first, bottom}, color, alpha);
        canvas_blend_pixel(canvas, (Point){right, bottom}, color, alpha);
    }
}

void canvas_round_corners(Canvas *canvas, Rect area, int radius, Color background)
{
    int limit = (area.width < area.height ? area.width : area.height) / 2;
    radius = radius > limit ? limit : (radius < 0 ? 0 : radius);
    for (int row = 0; row < radius; row++) {
        int edge = corner_edge(radius, row);
        int first = edge / 16;
        int covered = 16 * (first + 1) - edge;
        uint8_t alpha = (uint8_t)(255 - (covered - covered / 16));
        int top = area.y + row;
        int bottom = area.y + area.height - 1 - row;
        int right = area.x + area.width - 1 - first;
        for (int side = 0; side < 2; side++) {
            int y = side == 0 ? top : bottom;
            canvas_fill_rect(canvas, (Rect){area.x, y, first, 1}, background);
            canvas_fill_rect(canvas, (Rect){right + 1, y, first, 1}, background);
            canvas_blend_pixel(canvas, (Point){area.x + first, y}, background, alpha);
            canvas_blend_pixel(canvas, (Point){right, y}, background, alpha);
        }
    }
}

void canvas_fill_gradient(Canvas *canvas, Rect area, Color top, Color bottom)
{
    for (int row = 0; row < area.height; row++) {
        Color color = color_between(top, bottom, row, area.height - 1);
        canvas_fill_rect(canvas, (Rect){area.x, area.y + row, area.width, 1}, color);
    }
}

void canvas_blend_pixel(Canvas *canvas, Point point, Color color, uint8_t alpha)
{
    if (!contains(canvas->clip, point)) {
        return;
    }
    Color *pixel = pixel_address(canvas, point.x, point.y);
    *pixel = color_blend(*pixel, color, alpha);
}

Color canvas_pixel_at(const Canvas *canvas, int x, int y)
{
    return contains(canvas->bounds, (Point){x, y}) ? *pixel_address(canvas, x, y) : 0;
}
