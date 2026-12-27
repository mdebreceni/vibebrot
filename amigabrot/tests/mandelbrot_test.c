#include "mandelbrot.h"
#include "zoom.h"
#include "iteration_chooser.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    MandelbrotConfig config;
    uint8_t row[320];
    uint16_t column;
    unsigned long checksum = 0;
    ZoomRect rect;
    IterationChooser chooser = { 0, 0 };

    mandelbrot_default_config(&config);
    mandelbrot_init_square_table();
    assert(config.width == 320);
    assert(config.height == 200);
    assert(mandelbrot_iterations(0, 0, config.max_iterations) == config.max_iterations);
    assert(mandelbrot_iterations(0, (int16_t)MB_ONE, config.max_iterations) == config.max_iterations);
    assert(mandelbrot_iterations((int16_t)(-2 * MB_ONE), 0, config.max_iterations) == config.max_iterations);
    assert(mandelbrot_iterations(3 * MB_ONE, 0, config.max_iterations) < config.max_iterations);

    mandelbrot_render_row(&config, config.height / 2, row);

    iteration_chooser_press(&chooser, 64, 1);
    assert(chooser.active && chooser.value == 64);
    iteration_chooser_press(&chooser, 64, 1);
    assert(chooser.value == 65);
    iteration_chooser_press(&chooser, 64, -1);
    assert(chooser.value == 64);
    assert(iteration_chooser_accept(&chooser) == 64);
    assert(!chooser.active);
    iteration_chooser_press(&chooser, 64, 1);
    iteration_chooser_press(&chooser, 64, 1);
    iteration_chooser_cancel(&chooser);
    assert(!chooser.active && config.max_iterations == 64);
    iteration_chooser_press(&chooser, ITERATION_MAX, 1);
    iteration_chooser_press(&chooser, ITERATION_MAX, 1);
    assert(chooser.value == ITERATION_MAX);
    iteration_chooser_cancel(&chooser);
    iteration_chooser_press(&chooser, ITERATION_MIN, -1);
    iteration_chooser_press(&chooser, ITERATION_MIN, -1);
    assert(chooser.value == ITERATION_MIN);
    iteration_chooser_cancel(&chooser);
    for (column = 0; column < config.width; column++) {
        checksum = (checksum * 33UL) + row[column];
    }
    assert(checksum != 0);

    assert(zoom_rectangle(320, 200, 160, 100, 200, 110, &rect));
    assert(rect.left == 160 && rect.right == 200);
    assert(rect.top == 100 && rect.bottom == 125);
    assert(zoom_rectangle(320, 200, 160, 100, 120, 90, &rect));
    assert(rect.left == 120 && rect.right == 160);
    assert(rect.top == 75 && rect.bottom == 100);
    assert(zoom_rectangle(320, 200, 160, 100, 200, 90, &rect));
    assert(rect.left == 160 && rect.right == 200);
    assert(rect.top == 75 && rect.bottom == 100);
    assert(zoom_rectangle(320, 200, 160, 100, 120, 110, &rect));
    assert(rect.left == 120 && rect.right == 160);
    assert(rect.top == 100 && rect.bottom == 125);
    assert(zoom_rectangle(320, 200, 160, 100, 180, 140, &rect));
    assert(rect.left == 160 && rect.right == 224);
    assert(rect.top == 100 && rect.bottom == 140);
    assert(zoom_rectangle(320, 200, 160, 100, 140, 60, &rect));
    assert(rect.left == 96 && rect.right == 160);
    assert(rect.top == 60 && rect.bottom == 100);
    assert(zoom_rectangle(320, 200, 160, 100, 160, 60, &rect));
    assert(rect.left == 160 && rect.right == 224);
    assert(rect.top == 60 && rect.bottom == 100);
    assert(zoom_rectangle(320, 200, 160, 100, 200, 110, &rect));
    assert(zoom_apply(&config, &rect) == ZOOM_APPLIED);
    assert(config.x_min < config.x_max && config.y_min < config.y_max);
    assert(config.detailed_view);
    assert(config.x_max - config.x_min < 896L * MB_VIEW_SCALE);
    assert(config.y_max - config.y_min < 614L * MB_VIEW_SCALE);
    mandelbrot_render_row(&config, config.height / 2, row);
    assert(zoom_rectangle(320, 200, 160, 100, 160, 140, &rect));
    assert(rect.left == 160 && rect.right == 224);
    assert(rect.top == 100 && rect.bottom == 140);
    assert(!zoom_rectangle(320, 200, 160, 100, 160, 100, &rect));

    mandelbrot_default_config(&config);
    assert(zoom_rectangle(320, 200, 5, 5, 25, 0, &rect));
    assert(rect.left == 5 && rect.right == 25);
    assert(rect.top == -8 && rect.bottom == 5);
    assert(zoom_apply(&config, &rect) == ZOOM_APPLIED);

    mandelbrot_default_config(&config);
    assert(mandelbrot_detailed_iterations(0, 0, config.max_iterations) ==
        config.max_iterations);
    assert(mandelbrot_detailed_iterations(3L << MB_VIEW_FRACTION_BITS, 0,
        config.max_iterations) < config.max_iterations);
    /* These points share a Q4.8 pixel but have different Q8.24 results. */
    assert(mandelbrot_detailed_iterations(-12549358L, 1543504L, 64) !=
        mandelbrot_detailed_iterations(-12546002L, 1543504L, 64));
    assert(zoom_rectangle(320, 200, 160, 100, 200, 100, &rect));
    for (column = 0; column < 5; column++) {
        assert(zoom_apply(&config, &rect) == ZOOM_APPLIED);
    }
    assert(config.x_max - config.x_min < MB_VIEW_SCALE);
    assert(config.x_max - config.x_min >= config.width - 1);
    mandelbrot_render_row(&config, config.height / 2, row);

    {
        int32_t x_min = config.x_min;
        int32_t x_max = config.x_max;
        assert(zoom_rectangle(320, 200, 160, 100, 161, 101, &rect));
        assert(zoom_apply(&config, &rect) == ZOOM_PRECISION_LIMIT);
        assert(config.x_min == x_min && config.x_max == x_max);
    }
    rect.left = 0;
    rect.top = 0;
    rect.right = 319;
    rect.bottom = 199;
    assert(zoom_apply(&config, &rect) == ZOOM_NOT_SMALLER);

    puts("Mandelbrot integer math tests passed.");
    return 0;
}
