#include "mandelbrot.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    MandelbrotConfig config;
    uint8_t row[320];
    uint16_t column;
    unsigned long checksum = 0;

    mandelbrot_default_config(&config);
    mandelbrot_init_square_table();
    assert(config.width == 320);
    assert(config.height == 200);
    assert(mandelbrot_iterations(0, 0, config.max_iterations) == config.max_iterations);
    assert(mandelbrot_iterations(0, (int16_t)MB_ONE, config.max_iterations) == config.max_iterations);
    assert(mandelbrot_iterations((int16_t)(-2 * MB_ONE), 0, config.max_iterations) == config.max_iterations);
    assert(mandelbrot_iterations(3 * MB_ONE, 0, config.max_iterations) < config.max_iterations);

    mandelbrot_render_row(&config, config.height / 2, row);
    for (column = 0; column < config.width; column++) {
        checksum = (checksum * 33UL) + row[column];
    }
    assert(checksum != 0);

    puts("Mandelbrot integer math tests passed.");
    return 0;
}
