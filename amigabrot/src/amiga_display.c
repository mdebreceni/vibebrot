#include "amiga_display.h"

#ifdef __AMIGA_APP__
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>

static void set_palette(struct Screen *screen)
{
    static const UWORD palette[16][3] = {
        { 0, 0, 0 }, { 1, 1, 3 }, { 1, 2, 6 }, { 1, 4, 9 },
        { 1, 6, 12 }, { 2, 8, 15 }, { 4, 10, 15 }, { 6, 12, 14 },
        { 8, 14, 12 }, { 10, 15, 9 }, { 13, 15, 6 }, { 15, 14, 3 },
        { 15, 11, 1 }, { 15, 8, 1 }, { 13, 4, 1 }, { 10, 1, 1 }
    };
    UWORD pen;

    for (pen = 0; pen < 16; pen++) {
        SetRGB4(&screen->ViewPort, pen,
            palette[pen][0], palette[pen][1], palette[pen][2]);
    }
}

int amiga_display_open(AmigaDisplay *display, uint16_t width, uint16_t height)
{
    struct Screen *screen;
    struct Window *window;

    screen = OpenScreenTags(NULL,
        SA_Depth, 4,
        SA_Width, width,
        SA_Height, height,
        SA_Title, (ULONG)"Amiga Mandelbrot",
        TAG_DONE);
    if (!screen) {
        return 0;
    }

    window = OpenWindowTags(NULL,
        WA_CustomScreen, (ULONG)screen,
        WA_Left, 0,
        WA_Top, 0,
        WA_Width, width,
        WA_Height, height,
        WA_Borderless, TRUE,
        WA_IDCMP, IDCMP_CLOSEWINDOW | IDCMP_RAWKEY,
        TAG_DONE);
    if (!window) {
        CloseScreen(screen);
        return 0;
    }

    display->screen = screen;
    display->window = window;
    set_palette(screen);
    return 1;
}

void amiga_display_close(AmigaDisplay *display)
{
    if (display->window) {
        CloseWindow((struct Window *)display->window);
    }
    if (display->screen) {
        CloseScreen((struct Screen *)display->screen);
    }
    display->window = NULL;
    display->screen = NULL;
}

void amiga_display_draw_row(AmigaDisplay *display, uint16_t row, const uint8_t *pixels, uint16_t width)
{
    struct RastPort *rast_port = ((struct Window *)display->window)->RPort;
    uint16_t column;

    for (column = 0; column < width; column++) {
        SetAPen(rast_port, pixels[column]);
        WritePixel(rast_port, column, row);
    }
}

int amiga_display_poll(AmigaDisplay *display)
{
    struct Window *window = (struct Window *)display->window;
    struct IntuiMessage *message;
    int event = AMIGA_DISPLAY_EVENT_NONE;

    while ((message = (struct IntuiMessage *)GetMsg(window->UserPort)) != NULL) {
        ULONG class = message->Class;
        UWORD code = message->Code;
        ReplyMsg((struct Message *)message);

        if (class == IDCMP_CLOSEWINDOW || (class == IDCMP_RAWKEY && code == 0x45)) {
            event = AMIGA_DISPLAY_EVENT_QUIT;
        }
    }
    return event;
}

void amiga_display_wait(AmigaDisplay *display)
{
    struct Window *window = (struct Window *)display->window;
    Wait(1L << window->UserPort->mp_SigBit);
}

#else

int amiga_display_open(AmigaDisplay *display, uint16_t width, uint16_t height)
{
    (void)display;
    (void)width;
    (void)height;
    return 1;
}

void amiga_display_close(AmigaDisplay *display)
{
    (void)display;
}

void amiga_display_draw_row(AmigaDisplay *display, uint16_t row, const uint8_t *pixels, uint16_t width)
{
    (void)display;
    (void)row;
    (void)pixels;
    (void)width;
}

int amiga_display_poll(AmigaDisplay *display)
{
    (void)display;
    return AMIGA_DISPLAY_EVENT_NONE;
}

void amiga_display_wait(AmigaDisplay *display)
{
    (void)display;
}

#endif
