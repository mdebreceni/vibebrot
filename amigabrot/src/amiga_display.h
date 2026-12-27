#ifndef AMIGA_DISPLAY_H
#define AMIGA_DISPLAY_H

#include <stdint.h>
#include "zoom.h"

typedef struct AmigaDisplayEvent {
    int type;
    int16_t x;
    int16_t y;
} AmigaDisplayEvent;

#define AMIGA_DISPLAY_EVENT_NONE 0
#define AMIGA_DISPLAY_EVENT_QUIT 1
#define AMIGA_DISPLAY_EVENT_DOWN 2
#define AMIGA_DISPLAY_EVENT_MOVE 3
#define AMIGA_DISPLAY_EVENT_UP 4
#define AMIGA_DISPLAY_EVENT_ESCAPE 5
#define AMIGA_DISPLAY_EVENT_PLUS 6
#define AMIGA_DISPLAY_EVENT_MINUS 7
#define AMIGA_DISPLAY_EVENT_ENTER 8

typedef struct AmigaDisplay {
    void *screen;
    void *window;
    ZoomRect preview;
    int preview_active;
    int iterations_active;
    uint16_t iterations_value;
    int zoom_feedback;
} AmigaDisplay;

int amiga_display_open(AmigaDisplay *display, uint16_t width, uint16_t height);
void amiga_display_close(AmigaDisplay *display);
void amiga_display_draw_row(AmigaDisplay *display, uint16_t row, const uint8_t *pixels, uint16_t width);
AmigaDisplayEvent amiga_display_poll(AmigaDisplay *display);
void amiga_display_wait(AmigaDisplay *display);
void amiga_display_clear(AmigaDisplay *display);
void amiga_display_preview(AmigaDisplay *display, const ZoomRect *rect,
    const uint8_t *pixels, uint16_t width, uint16_t height);
void amiga_display_refresh_preview(AmigaDisplay *display, uint16_t width,
    uint16_t height);
void amiga_display_iterations(AmigaDisplay *display, int visible,
    uint16_t value, const uint8_t *pixels, uint16_t width, uint16_t height);
void amiga_display_refresh_iterations(AmigaDisplay *display, uint16_t width);
void amiga_display_zoom_feedback(AmigaDisplay *display, int reason,
    const uint8_t *pixels, uint16_t width, uint16_t height);
void amiga_display_refresh_zoom_feedback(AmigaDisplay *display, uint16_t width);

#endif
