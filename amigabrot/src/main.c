#include "amiga_display.h"
#include "mandelbrot.h"
#include "iteration_chooser.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void usage(void)
{
    printf("%s [ITER=10..100]\n", MB_PROGRAM_NAME);
    printf("Renders a 320x200 Mandelbrot set using integer arithmetic.\n");
}

static int parse_args(MandelbrotConfig *config, int argc, char **argv)
{
    int argument;

    mandelbrot_default_config(config);
    for (argument = 1; argument < argc; argument++) {
        if (strncmp(argv[argument], "ITER=", 5) == 0) {
            unsigned long iterations = strtoul(argv[argument] + 5, NULL, 10);
            if (iterations < ITERATION_MIN || iterations > ITERATION_MAX) {
                printf("ITER must be between 10 and 100.\n");
                return 0;
            }
            config->max_iterations = (uint16_t)iterations;
        } else if (strcmp(argv[argument], "?") == 0 || strcmp(argv[argument], "-h") == 0) {
            usage();
            return 0;
        } else {
            printf("Unknown argument: %s\n", argv[argument]);
            usage();
            return 0;
        }
    }
    return 1;
}

static uint8_t image[320 * 200];

static void accept_iterations(IterationChooser *chooser, MandelbrotConfig *config,
    AmigaDisplay *display, uint16_t *row)
{
    uint16_t selected = iteration_chooser_accept(chooser);

    amiga_display_iterations(display, 0, 0, image, config->width, config->height);
    if (selected == config->max_iterations) return;
    config->max_iterations = selected;
    memset(image, 0, sizeof image);
    amiga_display_clear(display);
    *row = 0;
}

int main(int argc, char **argv)
{
    MandelbrotConfig config;
    AmigaDisplay display;
    uint8_t pixels[320];
    uint16_t row = 0;
    int dragging = 0;
    int16_t start_x = 0, start_y = 0;
    int running = 1;
    IterationChooser chooser = { 0, 0 };

    if (!parse_args(&config, argc, argv)) {
        return 20;
    }
    mandelbrot_init_square_table();
    if (!amiga_display_open(&display, config.width, config.height)) {
        printf("Unable to open a 320x200x4 Amiga screen.\n");
        return 20;
    }

    amiga_display_clear(&display);
    while (running) {
        AmigaDisplayEvent event;
        if (row < config.height) {
            mandelbrot_render_row(&config, row, pixels);
            memcpy(image + (size_t)row * config.width, pixels, config.width);
            amiga_display_draw_row(&display, row, pixels, config.width);
            amiga_display_refresh_preview(&display, config.width, config.height);
            amiga_display_refresh_iterations(&display, config.width);
            amiga_display_refresh_zoom_feedback(&display, config.width);
            row++;
        }
        while ((event = amiga_display_poll(&display)).type != AMIGA_DISPLAY_EVENT_NONE) {
            ZoomRect rect;
            int valid;
            if (event.type == AMIGA_DISPLAY_EVENT_QUIT) {
                running = 0;
                break;
            }
            if (event.type == AMIGA_DISPLAY_EVENT_ESCAPE) {
                int was_active = chooser.active || dragging || display.zoom_feedback;
                if (chooser.active) {
                    iteration_chooser_cancel(&chooser);
                    amiga_display_iterations(&display, 0, 0, image,
                        config.width, config.height);
                }
                dragging = 0;
                amiga_display_preview(&display, NULL, image, config.width, config.height);
                amiga_display_zoom_feedback(&display, 0, image,
                    config.width, config.height);
                if (!was_active) {
                    running = 0;
                    break;
                }
            } else if (event.type == AMIGA_DISPLAY_EVENT_ENTER && chooser.active) {
                dragging = 0;
                amiga_display_preview(&display, NULL, image, config.width, config.height);
                accept_iterations(&chooser, &config, &display, &row);
                if (row == 0) break;
            } else if (event.type == AMIGA_DISPLAY_EVENT_PLUS ||
                event.type == AMIGA_DISPLAY_EVENT_MINUS) {
                iteration_chooser_press(&chooser, config.max_iterations,
                    event.type == AMIGA_DISPLAY_EVENT_PLUS ? 1 : -1);
                amiga_display_iterations(&display, 1, chooser.value, image,
                    config.width, config.height);
            } else if (event.type == AMIGA_DISPLAY_EVENT_DOWN &&
                event.x >= 0 && event.x < config.width &&
                event.y >= 0 && event.y < config.height) {
                start_x = event.x;
                start_y = event.y;
                dragging = 1;
                amiga_display_zoom_feedback(&display, 0, image,
                    config.width, config.height);
                amiga_display_preview(&display, NULL, image, config.width, config.height);
            } else if (dragging && (event.type == AMIGA_DISPLAY_EVENT_MOVE ||
                event.type == AMIGA_DISPLAY_EVENT_UP)) {
                valid = zoom_rectangle(config.width, config.height,
                    start_x, start_y, event.x, event.y, &rect);
                if (event.type == AMIGA_DISPLAY_EVENT_UP) {
                    int result = valid ? zoom_apply(&config, &rect) : 0;
                    dragging = 0;
                    amiga_display_preview(&display, NULL, image, config.width, config.height);
                    if (result == ZOOM_APPLIED) {
                        memset(image, 0, sizeof image);
                        amiga_display_clear(&display);
                        if (chooser.active)
                            amiga_display_iterations(&display, 1, chooser.value,
                                image, config.width, config.height);
                        row = 0;
                        break;
                    } else if (result) {
                        amiga_display_zoom_feedback(&display, result, image,
                            config.width, config.height);
                    }
                } else {
                    amiga_display_preview(&display, valid ? &rect : NULL,
                        image, config.width, config.height);
                }
            }
        }
#ifdef __AMIGA_APP__
        if (running && row == config.height) {
            amiga_display_wait(&display);
        }
#else
        if (row == config.height) break;
#endif
    }

    amiga_display_close(&display);
    return 0;
}
