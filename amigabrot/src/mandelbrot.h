#ifndef MANDELBROT_H
#define MANDELBROT_H

#include <stdint.h>

/* Coordinates and intermediate values use signed Q4.8 fixed-point math. */
#define MB_FRACTION_BITS 8
#define MB_ONE (1L << MB_FRACTION_BITS)
#define MB_MAX_ITERATIONS 64
#define MB_VALUE_MIN (-8192)
#define MB_VALUE_MAX 8191
/* View bounds use Q8.24 so repeated zooms retain subpixel detail. */
#define MB_VIEW_FRACTION_BITS 24
#define MB_VIEW_SCALE 65536L

#ifndef MB_PROGRAM_NAME
#if defined(MB_VARIANT_32)
#define MB_PROGRAM_NAME "AmigaBrot32"
#elif defined(MB_VARIANT_16)
#define MB_PROGRAM_NAME "AmigaBrot16"
#else
#define MB_PROGRAM_NAME "AmigaBrot"
#endif
#endif

typedef struct MandelbrotConfig {
    uint16_t width;
    uint16_t height;
    uint16_t max_iterations;
    int32_t x_min;
    int32_t x_max;
    int32_t y_min;
    int32_t y_max;
    uint8_t detailed_view;
} MandelbrotConfig;

void mandelbrot_default_config(MandelbrotConfig *config);
void mandelbrot_init_square_table(void);
uint16_t mandelbrot_iterations(int32_t real, int32_t imaginary, uint16_t max_iterations);
void mandelbrot_render_row(const MandelbrotConfig *config, uint16_t row, uint8_t *pixels);
void mandelbrot_render_detailed_row(const MandelbrotConfig *config,
    uint16_t row, uint8_t *pixels);
void mandelbrot_render_detailed_missing_row(const MandelbrotConfig *config,
    uint16_t row, uint8_t *pixels, const uint8_t *valid);
uint16_t mandelbrot_detailed_iterations(int32_t real, int32_t imaginary,
    uint16_t max_iterations);

#endif
