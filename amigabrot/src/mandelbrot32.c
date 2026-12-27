#include "mandelbrot.h"

#define MB_ESCAPE_RADIUS_SQUARED 1024L
#define MB_TABLE_SIZE 16384
#define MB_TABLE_OFFSET 8192

static uint32_t square_table[MB_TABLE_SIZE];

static int32_t clamp_value(int32_t value)
{
    if (value < -8192L) return -8192L;
    if (value > 8191L) return 8191L;
    return value;
}

static int32_t square_lookup(int32_t value)
{
    value = clamp_value(value);
    return (int32_t)square_table[value + MB_TABLE_OFFSET];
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
    int32_t value;
    uint32_t square = 0;

    square_table[MB_TABLE_OFFSET] = 0;
    for (value = 1; value <= 8191; value++) {
        square += (uint32_t)(value + value - 1);
        square_table[value + MB_TABLE_OFFSET] = square >> MB_FRACTION_BITS;
        square_table[MB_TABLE_OFFSET - value] = square >> MB_FRACTION_BITS;
    }
}

uint16_t mandelbrot_iterations(int32_t real, int32_t imaginary, uint16_t max_iterations)
{
    int32_t z_real = 0;
    int32_t z_imaginary = 0;
    uint16_t iteration = 0;

    real = clamp_value(real);
    imaginary = clamp_value(imaginary);
    while (iteration < max_iterations) {
        int32_t real_squared = square_lookup(z_real);
        int32_t imaginary_squared = square_lookup(z_imaginary);
        int32_t magnitude_squared = real_squared + imaginary_squared;
        int32_t real_plus_imaginary;

        if (magnitude_squared > MB_ESCAPE_RADIUS_SQUARED) {
            break;
        }
        real_plus_imaginary = clamp_value(z_real + z_imaginary);
        z_real = clamp_value(real_squared - imaginary_squared + real);
        z_imaginary = clamp_value(square_lookup(real_plus_imaginary) -
            magnitude_squared + imaginary);
        iteration++;
    }
    return iteration;
}

void mandelbrot_render_row(const MandelbrotConfig *config, uint16_t row, uint8_t *pixels)
{
    uint16_t column;
    int32_t x_min, x_max, y_min, y_max, imaginary;

    if (config->detailed_view) {
        mandelbrot_render_detailed_row(config, row, pixels);
        return;
    }
    x_min = config->x_min / MB_VIEW_SCALE;
    x_max = config->x_max / MB_VIEW_SCALE;
    y_min = config->y_min / MB_VIEW_SCALE;
    y_max = config->y_max / MB_VIEW_SCALE;
    imaginary = y_min + ((y_max - y_min) * (int32_t)row) /
        (int32_t)(config->height - 1);

    for (column = 0; column < config->width; column++) {
        int32_t real = x_min +
            ((x_max - x_min) * (int32_t)column) / (int32_t)(config->width - 1);
        uint16_t iteration = mandelbrot_iterations(real, imaginary, config->max_iterations);
        pixels[column] = iteration == config->max_iterations ? 0 : (uint8_t)(1 + iteration % 14);
    }
}
