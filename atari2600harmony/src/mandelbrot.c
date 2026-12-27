#include <stdint.h>

/* CDFJ+ display data RAM. The first byte is the ARM call selector. */
#define DDR ((volatile uint8_t *)0x40000800u)
#define QPTR ((volatile uint32_t *)0x40000098u)
#define QINC ((volatile uint32_t *)0x40000124u)
#define ROWS 96
#define WIDTH 32
#define SCANLINES 192
#define STREAM(n) (0x100u + (n) * SCANLINES)
#define QONE 65536L

static int32_t center_x;
static int32_t span;
static uint16_t pixel;
static uint8_t target;
static uint8_t fire_was_down;
static uint8_t move_wait;

static void point_bit(uint8_t x, uint8_t y)
{
    uint8_t stream, bit;
    if (x < 8) { stream = 0; bit = 0x80u >> x; }
    else if (x < 16) { stream = 1; bit = 1u << (x - 8); }
    else if (x < 20) { stream = 2; bit = 0x10u << (x - 16); }
    else if (x < 28) { stream = 3; bit = 0x80u >> (x - 20); }
    else { stream = 4; bit = 1u << (x - 28); }
    uint16_t offset = STREAM(stream) + (uint16_t)y * 2;
    DDR[offset] ^= bit;
    DDR[offset + 1] ^= bit;
}

static void clear_image(void)
{
    for (unsigned i = 0x100; i < 0x100 + 5 * SCANLINES; ++i)
        DDR[i] = 0;
    pixel = 0;
    point_bit(target, ROWS / 2);
}

static int32_t qmul(int32_t a, int32_t b)
{
    return (int32_t)(((int64_t)a * b) >> 16);
}

static void render_pixel(void)
{
    if (pixel >= WIDTH * ROWS) return;
    unsigned x = pixel % WIDTH;
    unsigned y = pixel / WIDTH;
    int32_t cr = center_x + ((int32_t)(2 * (int)x - WIDTH + 1) * span) / (2 * WIDTH);
    int32_t ci = ((int32_t)(2 * (int)y - ROWS + 1) * span * 3) / (4 * ROWS);
    int32_t zr = 0, zi = 0;
    unsigned iteration;
    for (iteration = 0; iteration < 32; ++iteration) {
        int32_t rr = qmul(zr, zr), ii = qmul(zi, zi);
        if (rr + ii > 4 * QONE) break;
        int32_t next_i = 2 * qmul(zr, zi) + ci;
        zr = rr - ii + cr;
        zi = next_i;
    }
    if (iteration == 32) {
        if (y == ROWS / 2 && x == target) point_bit(x, y);
        point_bit(x, y);
        if (y == ROWS / 2 && x == target) point_bit(x, y);
    }
    ++pixel;
}

static void input(void)
{
    uint8_t joystick = DDR[1], switches = DDR[2];
    uint8_t fire = !(DDR[3] & 0x80);
    if (!(switches & 1)) {
        center_x = -QONE / 2;
        span = 3 * QONE;
        target = WIDTH / 2;
        clear_image();
    }
    if (move_wait) --move_wait;
    else {
        uint8_t old = target;
        if (!(joystick & 0x40) && target > 0) --target;
        else if (!(joystick & 0x80) && target < WIDTH - 1) ++target;
        if (old != target) {
            point_bit(old, ROWS / 2);
            point_bit(target, ROWS / 2);
            move_wait = 5;
        }
    }
    if (fire && !fire_was_down && span > 1024) {
        center_x += ((int32_t)(2 * target - WIDTH + 1) * span) / (2 * WIDTH);
        span >>= 1;
        target = WIDTH / 2;
        clear_image();
    }
    fire_was_down = fire;
}

int main(void)
{
    switch (DDR[0]) {
    case 0:
        center_x = -QONE / 2;
        span = 3 * QONE;
        target = WIDTH / 2;
        for (unsigned i = 0; i < 5; ++i) QINC[i] = 0x100;
        clear_image();
        break;
    case 1:
        for (unsigned i = 0; i < 5; ++i) QPTR[i] = STREAM(i) << 16;
        for (unsigned i = 0; i < 8; ++i) render_pixel();
        break;
    case 2:
        input();
        for (unsigned i = 0; i < 8; ++i) render_pixel();
        break;
    }
    return 0;
}
