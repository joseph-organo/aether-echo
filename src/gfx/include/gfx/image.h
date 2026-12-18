#pragma once

#include "gfx/canvas.h"

enum {
    IMAGE_BRIGHTNESS_FULL = 32,
    IMAGE_SMOOTH_MAX_WIDTH = 128,
    IMAGE_COVER_RADIUS_PERCENT = 8
};

typedef struct Image {
    const Color *pixels;
    int width;
    int height;
} Image;

typedef struct Quad {
    int left;
    int width;
    int left_top;
    int left_height;
    int right_top;
    int right_height;
    int radius;
} Quad;

typedef struct QuadLight {
    uint16_t left;
    uint16_t right;
} QuadLight;

void image_draw_quad(Canvas *canvas, Image image, Quad quad);
void image_draw_quad_lit(Canvas *canvas, Image image, Quad quad, QuadLight light);
void image_draw_reflection(Canvas *canvas, Image image, Quad quad, QuadLight light, int rows);
void image_draw_smooth(Canvas *canvas, Image image, Rect area, unsigned brightness);
int image_cover_radius(int size);
void image_draw_cover(Canvas *canvas, Image image, Rect area, unsigned brightness,
                      Color background);
void image_fill_quad(Canvas *canvas, Quad quad, Color color);
