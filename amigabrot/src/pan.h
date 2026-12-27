#ifndef PAN_H
#define PAN_H

#include "mandelbrot.h"

int pan_pixel_valid(const uint8_t *valid, uint32_t index);
void pan_mark_pixel(uint8_t *valid, uint32_t index);
int pan_row_needs_render(const uint8_t *valid, uint16_t row, uint16_t width);
void pan_shift_image(const uint8_t *source, const uint8_t *source_valid,
    uint8_t *destination, uint8_t *destination_valid, uint16_t width,
    uint16_t height, int16_t dx, int16_t dy);
int pan_apply_view(MandelbrotConfig *config, int16_t dx, int16_t dy);
void pan_pack_planes(const uint8_t *pixels, uint8_t *planes[4],
    uint16_t width, uint16_t height, uint16_t bytes_per_row);

#endif
