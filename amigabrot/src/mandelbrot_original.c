#include "mandelbrot.h"

#define MB_X_MIN (-640L)
#define MB_X_MAX 256L
#define MB_Y_MIN (-307L)
#define MB_Y_MAX 307L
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
    int32_t real = MB_X_MIN;
    int32_t imaginary = MB_Y_MIN +
        ((MB_Y_MAX - MB_Y_MIN) * (int32_t)row) / (int32_t)(config->height - 1);

    for (column = 0; column < config->width; column++) {
        uint16_t iteration = mandelbrot_iterations(real, imaginary, config->max_iterations);
        pixels[column] = iteration == config->max_iterations ? 0 : (uint8_t)(1 + iteration % 15);
        real = MB_X_MIN + ((MB_X_MAX - MB_X_MIN) * (int32_t)(column + 1)) /
            (int32_t)(config->width - 1);
    }
}