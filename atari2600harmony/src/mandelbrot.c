#include <stdint.h>

/* CDFJ+ display data RAM. The first byte is the ARM call selector. */
#ifndef HARMONY_HOST_TEST
#define DDR ((volatile uint8_t *)0x40000800u)
#define QPTR ((volatile uint32_t *)0x40000098u)
#define QINC ((volatile uint32_t *)0x40000124u)
#endif
#define ROWS 96
#define WIDTH 32
#define SCANLINES 192
#define STREAM(n) (0x100u + (n) * SCANLINES)
#define SPRITE_STREAM STREAM(5)
#define CURSOR_COLOR 0x10u
#define CURSOR_X 0x11u
#define QONE 65536L
#define ITERATIONS_PER_CALL 256
#define PIXELS_PER_CALL 8

static const uint16_t iteration_limits[] = {
    32, 48, 64, 96, 128, 192, 256, 384, 512
};

static int32_t center_x;
static int32_t center_y;
static int32_t span;
static int32_t cr, ci, zr, zi;
static uint16_t pixel;
static uint16_t iteration;
static uint16_t iteration_limit;
static uint8_t target_x;
static uint8_t target_y;
static uint8_t zoom_level;
static uint8_t pixel_active;
static uint8_t fire_was_down;
static uint8_t move_wait;

static void plot_inside(uint8_t x, uint8_t y)
{
    uint8_t stream, bit;
    if (x < 8) { stream = 0; bit = 0x80u >> x; }
    else if (x < 16) { stream = 1; bit = 1u << (x - 8); }
    else if (x < 20) { stream = 2; bit = 0x10u << (x - 16); }
    else if (x < 28) { stream = 3; bit = 0x80u >> (x - 20); }
    else { stream = 4; bit = 1u << (x - 28); }
    uint16_t offset = STREAM(stream) + (uint16_t)y * 2;
    DDR[offset] |= bit;
    DDR[offset + 1] |= bit;
}

static void clear_image(void)
{
    for (unsigned i = 0x100; i < 0x100 + 5 * SCANLINES; ++i)
        DDR[i] = 0;
    pixel = 0;
    pixel_active = 0;
}

static void draw_cursor(uint8_t y, uint8_t graphics)
{
    unsigned first = y * 2u;
    if (first >= 2) first -= 2;
    for (unsigned i = 0; i < 6 && first + i < SCANLINES; ++i)
        DDR[SPRITE_STREAM + first + i] = graphics;
}

static void publish_cursor(void)
{
    DDR[CURSOR_COLOR] = span > 1024 ? 0x1e : 0x4e;
    DDR[CURSOR_X] = target_x;
}

static int32_t qmul(int32_t a, int32_t b)
{
    return (int32_t)(((int64_t)a * b) >> 16);
}

static void render_work(void)
{
    unsigned pixels_started = pixel_active ? 1 : 0;
    for (unsigned work = 0; work < ITERATIONS_PER_CALL && pixel < WIDTH * ROWS; ++work) {
        if (!pixel_active) {
            if (pixels_started == PIXELS_PER_CALL) break;
            ++pixels_started;
            unsigned x = pixel % WIDTH;
            unsigned y = pixel / WIDTH;
            cr = center_x + ((int32_t)(2 * (int)x - WIDTH + 1) * span) / (2 * WIDTH);
            ci = center_y + ((int32_t)(2 * (int)y - ROWS + 1) * span * 3) / (4 * ROWS);
            zr = zi = 0;
            iteration = 0;
            pixel_active = 1;
        }
        int32_t rr = qmul(zr, zr), ii = qmul(zi, zi);
        if (rr + ii > 4 * QONE) {
            pixel_active = 0;
            ++pixel;
            continue;
        }
        int32_t next_i = 2 * qmul(zr, zi) + ci;
        zr = rr - ii + cr;
        zi = next_i;
        if (++iteration == iteration_limit) {
            plot_inside(pixel % WIDTH, pixel / WIDTH);
            pixel_active = 0;
            ++pixel;
        }
    }
}

static void input(void)
{
    uint8_t joystick = DDR[1], switches = DDR[2];
    uint8_t fire = !(DDR[3] & 0x80);
    if (!(switches & 1)) {
        center_x = -QONE / 2;
        center_y = 0;
        span = 3 * QONE;
        zoom_level = 0;
        iteration_limit = iteration_limits[zoom_level];
        draw_cursor(target_y, 0);
        target_x = WIDTH / 2;
        target_y = ROWS / 2;
        draw_cursor(target_y, 0x80);
        clear_image();
        fire_was_down = fire;
        publish_cursor();
        return;
    }
    if (move_wait) --move_wait;
    else {
        uint8_t old_x = target_x;
        uint8_t old_y = target_y;
        if (!(joystick & 0x40) && target_x > 0) --target_x;
        else if (!(joystick & 0x80) && target_x < WIDTH - 1) ++target_x;
        if (!(joystick & 0x10) && target_y > 0) --target_y;
        else if (!(joystick & 0x20) && target_y < ROWS - 1) ++target_y;
        if (old_y != target_y) {
            draw_cursor(old_y, 0);
            draw_cursor(target_y, 0x80);
        }
        if (old_x != target_x || old_y != target_y) {
            move_wait = 5;
        }
    }
    if (fire && !fire_was_down && span > 1024) {
        center_x += ((int32_t)(2 * target_x - WIDTH + 1) * span) / (2 * WIDTH);
        center_y += ((int32_t)(2 * target_y - ROWS + 1) * span * 3) / (4 * ROWS);
        span >>= 1;
        ++zoom_level;
        iteration_limit = iteration_limits[zoom_level];
        draw_cursor(target_y, 0);
        target_x = WIDTH / 2;
        target_y = ROWS / 2;
        draw_cursor(target_y, 0x80);
        clear_image();
    }
    fire_was_down = fire;
    publish_cursor();
}

int main(void)
{
    switch (DDR[0]) {
    case 0:
        center_x = -QONE / 2;
        center_y = 0;
        span = 3 * QONE;
        zoom_level = 0;
        iteration_limit = iteration_limits[zoom_level];
        target_x = WIDTH / 2;
        target_y = ROWS / 2;
        for (unsigned i = 0; i < 7; ++i) QINC[i] = 0x100;
        clear_image();
        for (unsigned i = 0; i < SCANLINES; ++i) DDR[SPRITE_STREAM + i] = 0;
        draw_cursor(target_y, 0x80);
        publish_cursor();
        QPTR[6] = CURSOR_COLOR << 16;
        break;
    case 1:
        for (unsigned i = 0; i < 5; ++i) QPTR[i] = STREAM(i) << 16;
        QPTR[5] = SPRITE_STREAM << 16;
        QPTR[6] = CURSOR_COLOR << 16;
        render_work();
        break;
    case 2:
        input();
        render_work();
        break;
    }
    return 0;
}
