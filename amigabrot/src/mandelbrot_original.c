#include "mandelbrot.h"

#define MB_ESCAPE_RADIUS_SQUARED 1024L

static int32_t clamp_value(int32_t value)
{
    if (value < -8192L) {
        return -8192L;
    }
    if (value > 8191L) {
        return 8191L;
    }
    return value;
}

void mandelbrot_default_config(MandelbrotConfig *config)
{
    config->width = 320;
    config->height = 200;
    config->max_iterations = MB_MAX_ITERATIONS;
    config->x_min = -640L * MB_VIEW_SCALE;
    config->x_max = 256L * MB_VIEW_SCALE;
    config->y_min = -307L * MB_VIEW_SCALE;
    config->y_max = 307L * MB_VIEW_SCALE;
    config->detailed_view = 0;
}

void mandelbrot_init_square_table(void)
{
}

uint16_t mandelbrot_iterations(int32_t real, int32_t imaginary, uint16_t max_iterations)
{
    int32_t z_real = 0;
    int32_t z_imaginary = 0;
    uint16_t iteration = 0;

    real = clamp_value(real);
    imaginary = clamp_value(imaginary);
    while (iteration < max_iterations) {
        int32_t real_squared = (z_real * z_real) >> MB_FRACTION_BITS;
        int32_t imaginary_squared = (z_imaginary * z_imaginary) >> MB_FRACTION_BITS;
        int32_t magnitude_squared = real_squared + imaginary_squared;
        int32_t next_real;
        int32_t next_imaginary;

        if (magnitude_squared > MB_ESCAPE_RADIUS_SQUARED) {
            break;
        }

        next_real = real_squared - imaginary_squared + real;
        next_imaginary = ((2L * z_real * z_imaginary) >> MB_FRACTION_BITS) + imaginary;
        z_real = clamp_value(next_real);
        z_imaginary = clamp_value(next_imaginary);
        iteration++;
    }
    return iteration;
}

void mandelbrot_render_row(const MandelbrotConfig *config, uint16_t row, uint8_t *pixels)
{
    uint16_t column;
    int32_t x_min, x_max, y_min, y_max, real, imaginary;

    if (config->detailed_view) {
        mandelbrot_render_detailed_row(config, row, pixels);
        return;
    }
    x_min = config->x_min / MB_VIEW_SCALE;
    x_max = config->x_max / MB_VIEW_SCALE;
    y_min = config->y_min / MB_VIEW_SCALE;
    y_max = config->y_max / MB_VIEW_SCALE;
    real = x_min;
    imaginary = y_min + ((y_max - y_min) * (int32_t)row) /
        (int32_t)(config->height - 1);

    for (column = 0; column < config->width; column++) {
        uint16_t iteration = mandelbrot_iterations(real, imaginary, config->max_iterations);
        pixels[column] = iteration == config->max_iterations ? 0 : (uint8_t)(1 + iteration % 14);
        real = x_min + ((x_max - x_min) * (int32_t)(column + 1)) /
            (int32_t)(config->width - 1);
    }
}
