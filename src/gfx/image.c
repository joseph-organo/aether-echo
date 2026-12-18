#include "gfx/image.h"

#include <stdbool.h>

typedef struct Column {
    int x;
    int offset;
    int top;
    int height;
    int inset;
} Column;

static int max_of(int first, int second)
{
    return first > second ? first : second;
}

static int min_of(int first, int second)
{
    return first < second ? first : second;
}

static int interpolate(int from, int to, int offset, int span)
{
    return from + (to - from) * offset / span;
}

static int square_root(int value)
{
    int root = 0;
    while ((root + 1) * (root + 1) <= value) {
        root++;
    }
    return root;
}

static int corner_inset(int radius, int offset, int width)
{
    int edge = min_of(offset, width - 1 - offset);
    if (radius <= 0 || edge >= radius) {
        return 0;
    }
    int across = 2 * radius - (2 * edge + 1);
    int reach = square_root(4 * radius * radius - across * across);
    return radius - (reach + 1) / 2;
}

static Column column_at(Quad quad, int x)
{
    int offset = x - quad.left;
    Column column = {
        .x = x,
        .offset = offset,
        .top = interpolate(quad.left_top, quad.right_top, offset, quad.width),
        .height = interpolate(quad.left_height, quad.right_height, offset, quad.width),
    };
    column.inset =
        min_of(corner_inset(quad.radius, offset, quad.width), max_of(column.height - 1, 0) / 2);
    return column;
}

static Color *pixel_address(Canvas *canvas, int x, int y)
{
    Rect bounds = canvas->bounds;
    return &canvas->pixels[(y - bounds.y) * bounds.width + (x - bounds.x)];
}

enum {
    STEP_SHIFT = 16
};

typedef struct Sampler {
    const Color *column;
    uint32_t position;
    uint32_t step;
} Sampler;

static Sampler sampler_at(const Column *column, const Image *image, int quad_width, int skip)
{
    uint32_t height = (uint32_t)column->height;
    uint32_t step = (((uint32_t)image->height << STEP_SHIFT) + height - 1) / height;
    return (Sampler){
        .column = &image->pixels[column->offset * image->width / quad_width],
        .position = step * (uint32_t)skip,
        .step = step,
    };
}

static void draw_column(Canvas *canvas, Column column, const Image *image, int quad_width)
{
    Rect clip = canvas->clip;
    int first = max_of(column.top + column.inset, clip.y);
    int last = min_of(column.top + column.height - column.inset, clip.y + clip.height);
    if (first >= last) {
        return;
    }
    int stride = canvas->bounds.width;
    int width = image->width;
    Sampler sampler = sampler_at(&column, image, quad_width, first - column.top);
    Color *target = pixel_address(canvas, column.x, first);
    for (int count = last - first; count > 0; count--) {
        *target = sampler.column[(int)(sampler.position >> STEP_SHIFT) * width];
        target += stride;
        sampler.position += sampler.step;
    }
}

static unsigned light_at(QuadLight light, Column column, int quad_width)
{
    return (unsigned)interpolate(light.left, light.right, column.offset, quad_width);
}

static void draw_lit_column(Canvas *canvas, Column column, const Image *image, int quad_width,
                            unsigned light)
{
    Rect clip = canvas->clip;
    int first = max_of(column.top + column.inset, clip.y);
    int last = min_of(column.top + column.height - column.inset, clip.y + clip.height);
    if (first >= last) {
        return;
    }
    int stride = canvas->bounds.width;
    int width = image->width;
    Sampler sampler = sampler_at(&column, image, quad_width, first - column.top);
    Color *target = pixel_address(canvas, column.x, first);
    for (int count = last - first; count > 0; count--) {
        *target = color_scale(sampler.column[(int)(sampler.position >> STEP_SHIFT) * width], light);
        target += stride;
        sampler.position += sampler.step;
    }
}

static void draw_reflected_column(Canvas *canvas, Column column, const Image *image, int quad_width,
                                  unsigned light, int rows)
{
    Rect clip = canvas->clip;
    int top = column.top + column.height;
    int first = max_of(top, clip.y);
    int last = min_of(top + rows, clip.y + clip.height);
    if (first >= last) {
        return;
    }
    int skip = first - top;
    int stride = canvas->bounds.width;
    int width = image->width;
    int last_row = image->height - 1;
    Sampler sampler = sampler_at(&column, image, quad_width, skip);
    uint32_t fade_step = ((uint32_t)light << COLOR_LIGHT_SHIFT) / (uint32_t)rows;
    uint32_t faded = ((uint32_t)light << COLOR_LIGHT_SHIFT) - fade_step * (uint32_t)skip;
    Color *target = pixel_address(canvas, column.x, first);
    for (int count = last - first; count > 0; count--) {
        int row = max_of(last_row - (int)(sampler.position >> STEP_SHIFT), 0);
        *target = color_scale(sampler.column[row * width], faded >> COLOR_LIGHT_SHIFT);
        target += stride;
        sampler.position += sampler.step;
        faded -= fade_step;
    }
}

static void fill_column(Canvas *canvas, Column column, Color color)
{
    Rect clip = canvas->clip;
    int first = max_of(column.top + column.inset, clip.y);
    int last = min_of(column.top + column.height - column.inset, clip.y + clip.height);
    for (int y = first; y < last; y++) {
        *pixel_address(canvas, column.x, y) = color;
    }
}

static bool quad_visible(const Canvas *canvas, Quad quad, int *first, int *last)
{
    Rect clip = canvas->clip;
    *first = max_of(quad.left, clip.x);
    *last = min_of(quad.left + quad.width, clip.x + clip.width);
    return quad.width > 0 && *first < *last;
}

void image_draw_quad(Canvas *canvas, Image image, Quad quad)
{
    int first = 0;
    int last = 0;
    if (image.width <= 0 || image.height <= 0 || !quad_visible(canvas, quad, &first, &last)) {
        return;
    }
    for (int x = first; x < last; x++) {
        Column column = column_at(quad, x);
        if (column.height > 0) {
            draw_column(canvas, column, &image, quad.width);
        }
    }
}

void image_draw_quad_lit(Canvas *canvas, Image image, Quad quad, QuadLight light)
{
    if (light.left >= COLOR_LIGHT_FULL && light.right >= COLOR_LIGHT_FULL) {
        image_draw_quad(canvas, image, quad);
        return;
    }
    int first = 0;
    int last = 0;
    if (image.width <= 0 || image.height <= 0 || !quad_visible(canvas, quad, &first, &last)) {
        return;
    }
    for (int x = first; x < last; x++) {
        Column column = column_at(quad, x);
        if (column.height > 0) {
            draw_lit_column(canvas, column, &image, quad.width,
                            light_at(light, column, quad.width));
        }
    }
}

void image_draw_reflection(Canvas *canvas, Image image, Quad quad, QuadLight light, int rows)
{
    int first = 0;
    int last = 0;
    if (rows <= 0 || image.width <= 0 || image.height <= 0 ||
        !quad_visible(canvas, quad, &first, &last)) {
        return;
    }
    for (int x = first; x < last; x++) {
        Column column = column_at(quad, x);
        if (column.height > 0) {
            draw_reflected_column(canvas, column, &image, quad.width,
                                  light_at(light, column, quad.width), rows);
        }
    }
}

enum {
    FIELDS = 0x07E0F81F,
    WEIGHT_BITS = 5,
    WEIGHT_MAX = 1 << WEIGHT_BITS,
    FIXED_BITS = 16
};

static uint32_t blended[IMAGE_SMOOTH_MAX_WIDTH];

static uint32_t spread(Color color)
{
    uint32_t value = color;
    return (value | value << 16) & FIELDS;
}

static uint32_t mix_spread(uint32_t from, uint32_t to, unsigned weight)
{
    return (from * (WEIGHT_MAX - weight) + to * weight) >> WEIGHT_BITS & FIELDS;
}

static int source_position(int index, int step, int limit)
{
    int position = step / 2 - (1 << (FIXED_BITS - 1)) + index * step;
    int last = (limit - 1) << FIXED_BITS;
    return position < 0 ? 0 : (position > last ? last : position);
}

void image_draw_smooth(Canvas *canvas, Image image, Rect area, unsigned brightness)
{
    if (image.width <= 0 || image.width > IMAGE_SMOOTH_MAX_WIDTH || image.height <= 0 ||
        area.width <= 0 || area.height <= 0) {
        return;
    }
    Rect clip = canvas->clip;
    int top = max_of(area.y, clip.y);
    int bottom = min_of(area.y + area.height, clip.y + clip.height);
    int left = max_of(area.x, clip.x);
    int right = min_of(area.x + area.width, clip.x + clip.width);
    int step_x = (image.width << FIXED_BITS) / area.width;
    int step_y = (image.height << FIXED_BITS) / area.height;
    int last_x = (image.width - 1) << FIXED_BITS;
    int origin = step_x / 2 - (1 << (FIXED_BITS - 1)) + (left - area.x) * step_x;
    for (int y = top; y < bottom; y++) {
        int v = source_position(y - area.y, step_y, image.height);
        const Color *first = &image.pixels[(v >> FIXED_BITS) * image.width];
        const Color *second = v >> FIXED_BITS < image.height - 1 ? first + image.width : first;
        unsigned across_y = (unsigned)(v >> (FIXED_BITS - WEIGHT_BITS)) & (WEIGHT_MAX - 1);
        for (int column = 0; column < image.width; column++) {
            blended[column] = mix_spread(spread(first[column]), spread(second[column]), across_y);
        }
        Color *target = pixel_address(canvas, left, y);
        int position = origin;
        for (int x = left; x < right; x++, target++, position += step_x) {
            int u = position < 0 ? 0 : (position > last_x ? last_x : position);
            int column = u >> FIXED_BITS;
            int next = column < image.width - 1 ? column + 1 : column;
            unsigned across_x = (unsigned)(u >> (FIXED_BITS - WEIGHT_BITS)) & (WEIGHT_MAX - 1);
            uint32_t mixed = mix_spread(blended[column], blended[next], across_x);
            if (brightness != IMAGE_BRIGHTNESS_FULL) {
                mixed = mix_spread(0, mixed, brightness);
            }
            *target = (Color)(mixed | mixed >> 16);
        }
    }
}

int image_cover_radius(int size)
{
    return size * IMAGE_COVER_RADIUS_PERCENT / 100;
}

void image_draw_cover(Canvas *canvas, Image image, Rect area, unsigned brightness, Color background)
{
    image_draw_smooth(canvas, image, area, brightness);
    canvas_round_corners(canvas, area, image_cover_radius(min_of(area.width, area.height)),
                         background);
}

void image_fill_quad(Canvas *canvas, Quad quad, Color color)
{
    int first = 0;
    int last = 0;
    if (!quad_visible(canvas, quad, &first, &last)) {
        return;
    }
    for (int x = first; x < last; x++) {
        Column column = column_at(quad, x);
        if (column.height > 0) {
            fill_column(canvas, column, color);
        }
    }
}
