#include "mandelbrot.h"
#include "pan.h"
#include <stddef.h>

#define DETAIL_ONE (1L << MB_VIEW_FRACTION_BITS)
#define DETAIL_ESCAPE_RADIUS_SQUARED (4L * DETAIL_ONE)

uint16_t mandelbrot_detailed_iterations(int32_t real, int32_t imaginary,
    uint16_t max_iterations)
{
    int32_t z_real = 0;
    int32_t z_imaginary = 0;
    uint16_t iteration = 0;

    while (iteration < max_iterations) {
        int64_t real_squared = ((int64_t)z_real * z_real) >> MB_VIEW_FRACTION_BITS;
        int64_t imaginary_squared = ((int64_t)z_imaginary * z_imaginary) >> MB_VIEW_FRACTION_BITS;
        int32_t next_real, next_imaginary;

        if (real_squared + imaginary_squared > DETAIL_ESCAPE_RADIUS_SQUARED)
            break;
        next_real = (int32_t)(real_squared - imaginary_squared + real);
        next_imaginary = (int32_t)(((int64_t)2 * z_real * z_imaginary) >>
            MB_VIEW_FRACTION_BITS) + imaginary;
        z_real = next_real;
        z_imaginary = next_imaginary;
        iteration++;
    }
    return iteration;
}

void mandelbrot_render_detailed_row(const MandelbrotConfig *config,
    uint16_t row, uint8_t *pixels)
{
    mandelbrot_render_detailed_missing_row(config, row, pixels, NULL);
}

void mandelbrot_render_detailed_missing_row(const MandelbrotConfig *config,
    uint16_t row, uint8_t *pixels, const uint8_t *valid)
{
    int32_t x_span = config->x_max - config->x_min;
    int32_t y_span = config->y_max - config->y_min;
    int32_t x_step = x_span / (config->width - 1);
    int32_t x_remainder = x_span % (config->width - 1);
    int32_t y_step = y_span / (config->height - 1);
    int32_t y_remainder = y_span % (config->height - 1);
    int32_t imaginary = config->y_min + y_step * row +
        y_remainder * row / (config->height - 1);
    int32_t real = config->x_min;
    int32_t error = 0;
    uint16_t column;
    uint32_t offset = (uint32_t)row * config->width;

    for (column = 0; column < config->width; column++) {
        if (!valid || !pan_pixel_valid(valid, offset + column)) {
            uint16_t iteration = mandelbrot_detailed_iterations(real, imaginary,
                config->max_iterations);
            pixels[column] = iteration == config->max_iterations ? 0 :
                (uint8_t)(1 + iteration % 14);
        }
        real += x_step;
        error += x_remainder;
        if (error >= config->width - 1) {
            real++;
            error -= config->width - 1;
        }
    }
}
