#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static volatile uint8_t display_data[1536];
static volatile uint32_t pointers[7];
static volatile uint32_t increments[7];
#define HARMONY_HOST_TEST
#define DDR display_data
#define QPTR pointers
#define QINC increments
#define main arm_main
#include "../src/mandelbrot.c"
#undef main

static void call(uint8_t routine)
{
    DDR[0] = routine;
    arm_main();
}

static int pixel_is_inside(unsigned x, unsigned y)
{
    unsigned stream, bit;
    if (x < 8) { stream = 0; bit = 0x80u >> x; }
    else if (x < 16) { stream = 1; bit = 1u << (x - 8); }
    else if (x < 20) { stream = 2; bit = 0x10u << (x - 16); }
    else if (x < 28) { stream = 3; bit = 0x80u >> (x - 20); }
    else { stream = 4; bit = 1u << (x - 28); }
    return !!(DDR[STREAM(stream) + 2 * y] & bit);
}

int main(void)
{
    call(0);
    assert(target_x == 16 && target_y == 48);
    assert(zoom_level == 0 && iteration_limit == 32);
    assert(DDR[CURSOR_COLOR] == 0x1e);
    assert(DDR[SPRITE_STREAM + 94] == 0x80);
    for (unsigned i = 0; pixel < WIDTH * ROWS && i < 1000; ++i) call(1);
    assert(pixel == WIDTH * ROWS);
    assert(pixel_is_inside(15, 48) && pixel_is_inside(16, 48));

    DDR[1] = 0xaf; /* up and left, active low */
    DDR[2] = 0xff;
    DDR[3] = 0x80;
    call(2);
    assert(target_x == 15 && target_y == 47);
    assert(DDR[SPRITE_STREAM + 92] == 0x80);
    assert(DDR[SPRITE_STREAM + 99] == 0);
    DDR[1] = 0xff;
    for (unsigned i = 0; i < 5; ++i) call(2);
    DDR[1] = 0x5f; /* down and right */
    call(2);
    assert(target_x == 16 && target_y == 48);
    DDR[1] = 0xff;
    for (unsigned i = 0; i < 5; ++i) call(2);
    DDR[1] = 0xaf;
    call(2);
    assert(target_x == 15 && target_y == 47);
    DDR[1] = 0xff;
    DDR[3] = 0;
    call(2);
    assert(center_x == -35840 && center_y == -1536);
    assert(target_x == 16 && target_y == 48);
    assert(span == 98304);
    assert(zoom_level == 1 && iteration_limit == 48);
    for (unsigned i = 0; i < 7; ++i) {
        DDR[3] = 0x80;
        call(2);
        DDR[3] = 0;
        call(2);
    }
    assert(span == 768 && DDR[CURSOR_COLOR] == 0x4e);
    assert(zoom_level == 8 && iteration_limit == 512);
    center_x = center_y = 0;
    clear_image();
    pixel = 48 * WIDTH + 16;
    call(1);
    assert(pixel == 48 * WIDTH + 16 && iteration == 256 && pixel_active);
    call(1);
    assert(pixel == 48 * WIDTH + 17 && pixel_is_inside(16, 48));
    DDR[2] = 0xfe; /* Reset returns to the initial iteration limit. */
    call(2);
    assert(zoom_level == 0 && iteration_limit == 32);
    puts("renderer, progressive iterations, 2D zoom, and player cursor OK");
    return 0;
}
