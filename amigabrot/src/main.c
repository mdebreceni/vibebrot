#include "amiga_display.h"
#include "mandelbrot.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void usage(void)
{
    printf("%s [ITER=1..255]\n", MB_PROGRAM_NAME);
    printf("Renders a 320x200 Mandelbrot set using integer arithmetic.\n");
}

static int parse_args(MandelbrotConfig *config, int argc, char **argv)
{
    int argument;

    mandelbrot_default_config(config);
    for (argument = 1; argument < argc; argument++) {
        if (strncmp(argv[argument], "ITER=", 5) == 0) {
            unsigned long iterations = strtoul(argv[argument] + 5, NULL, 10);
            if (iterations == 0 || iterations > 255) {
                printf("ITER must be between 1 and 255.\n");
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

int main(int argc, char **argv)
{
    MandelbrotConfig config;
    AmigaDisplay display;
    uint8_t pixels[320];
    uint16_t row;
    int running = 1;

    if (!parse_args(&config, argc, argv)) {
        return 20;
    }
    mandelbrot_init_square_table();
    if (!amiga_display_open(&display, config.width, config.height)) {
        printf("Unable to open a 320x200x4 Amiga screen.\n");
        return 20;
    }

    for (row = 0; row < config.height && running; row++) {
        mandelbrot_render_row(&config, row, pixels);
        amiga_display_draw_row(&display, row, pixels, config.width);
        if (amiga_display_poll(&display) == AMIGA_DISPLAY_EVENT_QUIT) {
            running = 0;
        }
    }

#ifdef __AMIGA_APP__
    while (running) {
        if (amiga_display_poll(&display) == AMIGA_DISPLAY_EVENT_QUIT) {
            running = 0;
        } else {
            amiga_display_wait(&display);
        }
    }
#endif

    amiga_display_close(&display);
    return 0;
}
