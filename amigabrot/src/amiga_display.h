#ifndef AMIGA_DISPLAY_H
#define AMIGA_DISPLAY_H

#include <stdint.h>

typedef struct AmigaDisplay {
    void *screen;
    void *window;
} AmigaDisplay;

#define AMIGA_DISPLAY_EVENT_NONE 0
#define AMIGA_DISPLAY_EVENT_QUIT 1

int amiga_display_open(AmigaDisplay *display, uint16_t width, uint16_t height);
void amiga_display_close(AmigaDisplay *display);
void amiga_display_draw_row(AmigaDisplay *display, uint16_t row, const uint8_t *pixels, uint16_t width);
int amiga_display_poll(AmigaDisplay *display);
void amiga_display_wait(AmigaDisplay *display);

#endif
