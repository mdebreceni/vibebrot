#ifndef ZOOM_H
#define ZOOM_H

#include "mandelbrot.h"

typedef struct ZoomRect {
    int16_t left;
    int16_t top;
    int16_t right;
    int16_t bottom;
} ZoomRect;

#define ZOOM_APPLIED 1
#define ZOOM_NOT_SMALLER 2
#define ZOOM_PRECISION_LIMIT 3

/* The drag begins at one corner; the cursor touches an opposite edge. */
int zoom_rectangle(uint16_t width, uint16_t height, int16_t start_x,
    int16_t start_y, int16_t cursor_x, int16_t cursor_y, ZoomRect *rect);
/* Returns a result code; the view is unchanged unless the zoom succeeds. */
int zoom_apply(MandelbrotConfig *config, const ZoomRect *rect);

#endif
