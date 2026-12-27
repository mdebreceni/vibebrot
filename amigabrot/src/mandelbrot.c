#include "mandelbrot.h"

#define MB_ESCAPE_RADIUS_SQUARED 1024
#define MB_SQUARE_TABLE_SIZE 16384
#define MB_SQUARE_TABLE_OFFSET 8192
#define MB_SQUARE_MAX 32767

static uint16_t square_table[MB_SQUARE_TABLE_SIZE];

static int16_t clamp_value(int32_t value)
{
    if (value < MB_VALUE_MIN) {
        return MB_VALUE_MIN;
    }
    if (value > MB_VALUE_MAX) {
        return MB_VALUE_MAX;
    }
    return (int16_t)value;
}

static uint16_t square_lookup(int16_t value)
{
    value = clamp_value(value);
    return square_table[value + MB_SQUARE_TABLE_OFFSET];
}

static int16_t saturating_add(int16_t left, int16_t right)
{
    return clamp_value((int32_t)left + (int32_t)right);
}

static int16_t saturating_subtract(int16_t left, int16_t right)
{
    return clamp_value((int32_t)left - (int32_t)right);
}

static uint16_t saturating_square_sum(uint16_t left, uint16_t right)
{
    if (left > MB_SQUARE_MAX - right) {
        return MB_SQUARE_MAX;
    }
    return (uint16_t)(left + right);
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

    /* Build n^2 by recurrence: n^2 = (n-1)^2 + (2n - 1). */
    square_table[MB_SQUARE_TABLE_OFFSET] = 0;
    for (value = 1; value <= MB_VALUE_MAX; value++) {
        square += (uint32_t)(value + value - 1);
        /* Store n^2 in fixed-point units, not the raw integer square. */
        if ((square >> MB_FRACTION_BITS) > MB_SQUARE_MAX) {
            square_table[value + MB_SQUARE_TABLE_OFFSET] = MB_SQUARE_MAX;
            square_table[MB_SQUARE_TABLE_OFFSET - value] = MB_SQUARE_MAX;
        } else {
            uint16_t scaled_square = (uint16_t)(square >> MB_FRACTION_BITS);
            square_table[value + MB_SQUARE_TABLE_OFFSET] = scaled_square;
            square_table[MB_SQUARE_TABLE_OFFSET - value] = scaled_square;
        }
    }
}

uint16_t mandelbrot_iterations(int32_t real, int32_t imaginary, uint16_t max_iterations)
{
    int16_t z_real = 0;
    int16_t z_imaginary = 0;
    uint16_t iteration = 0;

    real = clamp_value(real);
    imaginary = clamp_value(imaginary);

    while (iteration < max_iterations) {
        uint16_t real_squared = square_lookup(z_real);
        uint16_t imaginary_squared = square_lookup(z_imaginary);
        uint16_t magnitude_squared = saturating_square_sum(real_squared, imaginary_squared);
        int16_t real_plus_imaginary;
        int16_t real_difference;

        if (magnitude_squared > MB_ESCAPE_RADIUS_SQUARED) {
            break;
        }

        real_plus_imaginary = clamp_value((int32_t)z_real + z_imaginary);
        real_difference = saturating_add(
            saturating_subtract((int16_t)real_squared, (int16_t)imaginary_squared), real);
        z_imaginary = saturating_add(
            saturating_subtract((int16_t)square_lookup(real_plus_imaginary),
                (int16_t)magnitude_squared),
            imaginary);
        z_real = real_difference;
        iteration++;
    }

    return iteration;
}

void mandelbrot_render_row(const MandelbrotConfig *config, uint16_t row, uint8_t *pixels)
{
    uint16_t column;
    int16_t imaginary;
    int16_t real = (int16_t)(config->x_min / MB_VIEW_SCALE);
    int16_t real_step;
    int16_t real_remainder;
    int16_t real_error = 0;
    int16_t imaginary_step;
    int16_t imaginary_remainder;
    int16_t imaginary_error;
    int16_t width_denominator;
    int16_t height_denominator;

    if (row >= config->height) {
        return;
    }
    if (config->detailed_view) {
        mandelbrot_render_detailed_row(config, row, pixels);
        return;
    }

    width_denominator = (int32_t)config->width - 1;
    height_denominator = (int32_t)config->height - 1;
    if (width_denominator <= 0) {
        width_denominator = 1;
    }
    if (height_denominator <= 0) {
        height_denominator = 1;
    }

    real_step = (int16_t)(((config->x_max - config->x_min) / MB_VIEW_SCALE) / width_denominator);
    real_remainder = (int16_t)(((config->x_max - config->x_min) / MB_VIEW_SCALE) % width_denominator);
    imaginary_step = (int16_t)(((config->y_max - config->y_min) / MB_VIEW_SCALE) / height_denominator);
    imaginary_remainder = (int16_t)(((config->y_max - config->y_min) / MB_VIEW_SCALE) % height_denominator);
    imaginary = (int16_t)(config->y_min / MB_VIEW_SCALE);
    imaginary_error = 0;
    while (row > 0) {
        imaginary += imaginary_step;
        imaginary_error += imaginary_remainder;
        if (imaginary_error >= height_denominator) {
            imaginary++;
            imaginary_error -= height_denominator;
        }
        row--;
    }

    for (column = 0; column < config->width; column++) {
        uint16_t iteration = mandelbrot_iterations(real, imaginary, config->max_iterations);

        /* Zero is black (inside the set); other values select the palette. */
        pixels[column] = iteration == config->max_iterations
            ? 0
            : (uint8_t)(1 + (iteration % 14));

        real += real_step;
        real_error += real_remainder;
        if (real_error >= width_denominator) {
            real++;
            real_error -= width_denominator;
        }
    }
}
