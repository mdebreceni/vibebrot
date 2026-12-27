#include "pan.h"

#include <string.h>

int pan_pixel_valid(const uint8_t *valid, uint32_t index)
{
    return (valid[index >> 3] & (uint8_t)(1U << (index & 7))) != 0;
}

void pan_mark_pixel(uint8_t *valid, uint32_t index)
{
    valid[index >> 3] |= (uint8_t)(1U << (index & 7));
}

int pan_row_needs_render(const uint8_t *valid, uint16_t row, uint16_t width)
{
    uint16_t x;
    uint32_t start = (uint32_t)row * width;
    for (x = 0; x < width; x++) {
        if (!pan_pixel_valid(valid, start + x)) return 1;
    }
    return 0;
}

void pan_shift_image(const uint8_t *source, const uint8_t *source_valid,
    uint8_t *destination, uint8_t *destination_valid, uint16_t width,
    uint16_t height, int16_t dx, int16_t dy)
{
    uint16_t x, y;
    uint32_t pixel_count = (uint32_t)width * height;

    memset(destination, 0, pixel_count);
    memset(destination_valid, 0, (pixel_count + 7) / 8);
    for (y = 0; y < height; y++) {
        int32_t source_y = (int32_t)y - dy;
        if (source_y < 0 || source_y >= height) continue;
        for (x = 0; x < width; x++) {
            int32_t source_x = (int32_t)x - dx;
            uint32_t source_index, destination_index;
            if (source_x < 0 || source_x >= width) continue;
            source_index = (uint32_t)source_y * width + source_x;
            if (!pan_pixel_valid(source_valid, source_index)) continue;
            destination_index = (uint32_t)y * width + x;
            destination[destination_index] = source[source_index];
            pan_mark_pixel(destination_valid, destination_index);
        }
    }
}

int pan_apply_view(MandelbrotConfig *config, int16_t dx, int16_t dy)
{
    int64_t x_shift, y_shift, x_min, x_max, y_min, y_max;

    if (dx == 0 && dy == 0) return 1;
    x_shift = ((int64_t)(config->x_max - config->x_min) * dx) /
        (config->width - 1);
    y_shift = ((int64_t)(config->y_max - config->y_min) * dy) /
        (config->height - 1);
    x_min = (int64_t)config->x_min - x_shift;
    x_max = (int64_t)config->x_max - x_shift;
    y_min = (int64_t)config->y_min - y_shift;
    y_max = (int64_t)config->y_max - y_shift;
    if (x_min < INT32_MIN || x_max > INT32_MAX ||
        y_min < INT32_MIN || y_max > INT32_MAX) return 0;
    config->x_min = (int32_t)x_min;
    config->x_max = (int32_t)x_max;
    config->y_min = (int32_t)y_min;
    config->y_max = (int32_t)y_max;
    config->detailed_view = 1;
    return 1;
}

void pan_pack_planes(const uint8_t *pixels, uint8_t *planes[4],
    uint16_t width, uint16_t height, uint16_t bytes_per_row)
{
    uint16_t x, y, plane;
    uint32_t plane_size = (uint32_t)bytes_per_row * height;

    for (plane = 0; plane < 4; plane++)
        memset(planes[plane], 0, plane_size);
    for (y = 0; y < height; y++) {
        for (x = 0; x < width; x++) {
            uint8_t color = pixels[(uint32_t)y * width + x];
            uint8_t mask = (uint8_t)(0x80U >> (x & 7));
            uint32_t offset = (uint32_t)y * bytes_per_row + (x >> 3);
            for (plane = 0; plane < 4; plane++) {
                if (color & (1U << plane)) planes[plane][offset] |= mask;
            }
        }
    }
}
