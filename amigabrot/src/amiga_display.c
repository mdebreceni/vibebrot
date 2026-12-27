#include "amiga_display.h"
#include "pan.h"

#ifdef __AMIGA_APP__
#include <devices/inputevent.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void set_palette(struct Screen *screen)
{
    static const UWORD palette[16][3] = {
        { 0, 0, 0 }, { 1, 1, 3 }, { 1, 2, 6 }, { 1, 4, 9 },
        { 1, 6, 12 }, { 2, 8, 15 }, { 4, 10, 15 }, { 6, 12, 14 },
        { 8, 14, 12 }, { 10, 15, 9 }, { 13, 15, 6 }, { 15, 14, 3 },
        { 15, 11, 1 }, { 15, 8, 1 }, { 13, 4, 1 }, { 15, 15, 0 }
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
        /* Some systems use CTRL-select to drag screens instead of windows. */
        SA_Draggable, FALSE,
        SA_Title, (ULONG)"Amiga Mandelbrot",
        TAG_DONE);
    if (!screen) {
        return 0;
    }

    window = OpenWindowTags(NULL,
        WA_CustomScreen, (ULONG)screen,
        WA_Activate, TRUE,
        WA_Left, 0,
        WA_Top, 0,
        WA_Width, width,
        WA_Height, height,
        WA_Borderless, TRUE,
        /* macOS can deliver Ctrl-click as a right click in emulators. */
        WA_RMBTrap, TRUE,
        WA_IDCMP, IDCMP_CLOSEWINDOW | IDCMP_RAWKEY | IDCMP_VANILLAKEY |
            IDCMP_MOUSEBUTTONS | IDCMP_MOUSEMOVE,
        WA_ReportMouse, TRUE,
        TAG_DONE);
    if (!window) {
        CloseScreen(screen);
        return 0;
    }

    display->screen = screen;
    display->window = window;
    display->preview_active = 0;
    display->iterations_active = 0;
    display->zoom_feedback = 0;
    display->pan_bitmap = NULL;
    set_palette(screen);
    return 1;
}

void amiga_display_close(AmigaDisplay *display)
{
    amiga_display_pan_end(display);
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

void amiga_display_draw_missing_row(AmigaDisplay *display, uint16_t row,
    const uint8_t *pixels, const uint8_t *valid, uint16_t width)
{
    struct RastPort *rast_port = ((struct Window *)display->window)->RPort;
    uint32_t start = (uint32_t)row * width;
    uint16_t column;
    for (column = 0; column < width; column++) {
        if (!pan_pixel_valid(valid, start + column)) {
            SetAPen(rast_port, pixels[column]);
            WritePixel(rast_port, column, row);
        }
    }
}

int amiga_display_pan_begin(AmigaDisplay *display, const uint8_t *pixels,
    uint16_t width, uint16_t height)
{
    struct BitMap *bitmap = (struct BitMap *)malloc(sizeof(*bitmap));
    UWORD plane;

    if (!bitmap) return 0;
    InitBitMap(bitmap, 4, width, height);
    for (plane = 0; plane < 4; plane++) {
        bitmap->Planes[plane] = AllocRaster(width, height);
        if (!bitmap->Planes[plane]) {
            while (plane > 0) FreeRaster(bitmap->Planes[--plane], width, height);
            free(bitmap);
            return 0;
        }
    }
    /* Build a stable planar snapshot from the cached image, not window layers. */
    pan_pack_planes(pixels, bitmap->Planes, width, height, bitmap->BytesPerRow);
    display->pan_bitmap = bitmap;
    display->pan_width = width;
    display->pan_height = height;
    return 1;
}

void amiga_display_pan_update(AmigaDisplay *display, int16_t dx, int16_t dy)
{
    struct BitMap *screen_bitmap = ((struct Screen *)display->screen)->RastPort.BitMap;
    struct BitMap *snapshot = (struct BitMap *)display->pan_bitmap;
    int16_t source_x = dx < 0 ? -dx : 0;
    int16_t source_y = dy < 0 ? -dy : 0;
    int16_t dest_x = dx > 0 ? dx : 0;
    int16_t dest_y = dy > 0 ? dy : 0;
    int16_t copy_width = (int16_t)display->pan_width - (dx < 0 ? -dx : dx);
    int16_t copy_height = (int16_t)display->pan_height - (dy < 0 ? -dy : dy);

    /* This is a borderless, full-screen window; blit into the screen bitmap. */
    BltBitMap(snapshot, 0, 0, screen_bitmap, 0, 0,
        display->pan_width, display->pan_height, 0x00, 0x0F, NULL);
    if (copy_width > 0 && copy_height > 0) {
        BltBitMap(snapshot, source_x, source_y, screen_bitmap,
            dest_x, dest_y, copy_width, copy_height, 0xC0, 0x0F, NULL);
    }
    WaitBlit();
}

void amiga_display_pan_end(AmigaDisplay *display)
{
    struct BitMap *bitmap = (struct BitMap *)display->pan_bitmap;
    UWORD plane;

    if (!bitmap) return;
    WaitBlit();
    for (plane = 0; plane < 4; plane++)
        FreeRaster(bitmap->Planes[plane], display->pan_width, display->pan_height);
    free(bitmap);
    display->pan_bitmap = NULL;
}

AmigaDisplayEvent amiga_display_poll(AmigaDisplay *display)
{
    struct Window *window = (struct Window *)display->window;
    struct IntuiMessage *message;
    AmigaDisplayEvent event = { AMIGA_DISPLAY_EVENT_NONE, 0, 0 };

    while ((message = (struct IntuiMessage *)GetMsg(window->UserPort)) != NULL) {
        ULONG class = message->Class;
        UWORD code = message->Code;
        UWORD qualifier = message->Qualifier;
        event.x = message->MouseX;
        event.y = message->MouseY;
        ReplyMsg((struct Message *)message);

        if (class == IDCMP_CLOSEWINDOW) event.type = AMIGA_DISPLAY_EVENT_QUIT;
        else if ((class == IDCMP_RAWKEY && code == 0x45) ||
            (class == IDCMP_VANILLAKEY && code == 27))
            event.type = AMIGA_DISPLAY_EVENT_ESCAPE;
        else if ((class == IDCMP_RAWKEY && (code == 0x44 || code == 0x43)) ||
            (class == IDCMP_VANILLAKEY && code == 13))
            event.type = AMIGA_DISPLAY_EVENT_ENTER;
        else if (class == IDCMP_VANILLAKEY && code == '+')
            event.type = AMIGA_DISPLAY_EVENT_PLUS;
        else if (class == IDCMP_VANILLAKEY && code == '-')
            event.type = AMIGA_DISPLAY_EVENT_MINUS;
        else if (class == IDCMP_RAWKEY && code == 0x5e)
            event.type = AMIGA_DISPLAY_EVENT_PLUS;
        else if (class == IDCMP_RAWKEY && code == 0x4a)
            event.type = AMIGA_DISPLAY_EVENT_MINUS;
        else if (class == IDCMP_MOUSEBUTTONS && code == SELECTDOWN)
            event.type = (qualifier & IEQUALIFIER_CONTROL) ?
                AMIGA_DISPLAY_EVENT_PAN_DOWN : AMIGA_DISPLAY_EVENT_DOWN;
        else if (class == IDCMP_MOUSEBUTTONS && code == MENUDOWN)
            event.type = AMIGA_DISPLAY_EVENT_PAN_DOWN;
        else if (class == IDCMP_MOUSEBUTTONS && code == SELECTUP)
            event.type = AMIGA_DISPLAY_EVENT_UP;
        else if (class == IDCMP_MOUSEBUTTONS && code == MENUUP)
            event.type = AMIGA_DISPLAY_EVENT_UP;
        else if (class == IDCMP_MOUSEMOVE)
            event.type = AMIGA_DISPLAY_EVENT_MOVE;
        if (event.type != AMIGA_DISPLAY_EVENT_NONE) break;
    }
    return event;
}

void amiga_display_clear(AmigaDisplay *display)
{
    SetRast(((struct Window *)display->window)->RPort, 0);
    display->preview_active = 0;
    display->iterations_active = 0;
    display->zoom_feedback = 0;
}

static void outline(AmigaDisplay *display, const ZoomRect *rect,
    const uint8_t *pixels, uint16_t width, uint16_t height)
{
    struct RastPort *rast_port = ((struct Window *)display->window)->RPort;
    int32_t x, y;
    for (x = rect->left; x <= rect->right; x++) {
        if (x < 0 || x >= width || (x - rect->left) % 6 >= 3) continue;
        if (rect->top >= 0 && rect->top < height) {
            SetAPen(rast_port, pixels ? pixels[rect->top * width + x] : 15);
            WritePixel(rast_port, x, rect->top);
        }
        if (rect->bottom >= 0 && rect->bottom < height) {
            SetAPen(rast_port, pixels ? pixels[rect->bottom * width + x] : 15);
            WritePixel(rast_port, x, rect->bottom);
        }
    }
    for (y = rect->top; y <= rect->bottom; y++) {
        if (y < 0 || y >= height || (y - rect->top) % 6 >= 3) continue;
        if (rect->left >= 0 && rect->left < width) {
            SetAPen(rast_port, pixels ? pixels[y * width + rect->left] : 15);
            WritePixel(rast_port, rect->left, y);
        }
        if (rect->right >= 0 && rect->right < width) {
            SetAPen(rast_port, pixels ? pixels[y * width + rect->right] : 15);
            WritePixel(rast_port, rect->right, y);
        }
    }
}

void amiga_display_preview(AmigaDisplay *display, const ZoomRect *rect,
    const uint8_t *pixels, uint16_t width, uint16_t height)
{
    if (display->preview_active)
        outline(display, &display->preview, pixels, width, height);
    display->preview_active = rect != NULL;
    if (rect) {
        display->preview = *rect;
        outline(display, rect, NULL, width, height);
    }
    amiga_display_refresh_iterations(display, width);
    amiga_display_refresh_zoom_feedback(display, width);
}

void amiga_display_refresh_preview(AmigaDisplay *display, uint16_t width,
    uint16_t height)
{
    if (display->preview_active)
        outline(display, &display->preview, NULL, width, height);
}

static int16_t iterations_left(struct RastPort *rast_port, uint16_t width)
{
    return (int16_t)(width - TextLength(rast_port, "ITER 100", 8) - 2);
}

void amiga_display_refresh_iterations(AmigaDisplay *display, uint16_t width)
{
    struct RastPort *rast_port;
    char label[9];
    int16_t left;

    if (!display->iterations_active) return;
    rast_port = ((struct Window *)display->window)->RPort;
    left = iterations_left(rast_port, width);
    sprintf(label, "ITER %u", (unsigned)display->iterations_value);
    SetAPen(rast_port, 0);
    RectFill(rast_port, left, 0, width - 1, rast_port->TxHeight + 1);
    SetAPen(rast_port, 15);
    SetDrMd(rast_port, JAM1);
    Move(rast_port, left + 1, rast_port->TxBaseline + 1);
    Text(rast_port, label, (ULONG)strlen(label));
}

static int16_t feedback_right(struct RastPort *rast_port, uint16_t width)
{
    int32_t right = TextLength(rast_port, "SELECT SMALLER AREA", 19) + 2;
    return (int16_t)(right < width ? right : width - 1);
}

void amiga_display_refresh_zoom_feedback(AmigaDisplay *display, uint16_t width)
{
    struct RastPort *rast_port;
    const char *label;

    if (!display->zoom_feedback) return;
    rast_port = ((struct Window *)display->window)->RPort;
    switch (display->zoom_feedback) {
    case ZOOM_PRECISION_LIMIT: label = "MAX ZOOM REACHED"; break;
    case ZOOM_NOT_SMALLER: label = "SELECT SMALLER AREA"; break;
    case AMIGA_DISPLAY_FEEDBACK_PAN_UNAVAILABLE: label = "PAN UNAVAILABLE"; break;
    default: label = "PAN LIMIT REACHED"; break;
    }
    SetAPen(rast_port, 0);
    RectFill(rast_port, 0, 0, feedback_right(rast_port, width),
        rast_port->TxHeight + 1);
    SetAPen(rast_port, 15);
    SetDrMd(rast_port, JAM1);
    Move(rast_port, 1, rast_port->TxBaseline + 1);
    Text(rast_port, (STRPTR)label, (ULONG)strlen(label));
}

void amiga_display_zoom_feedback(AmigaDisplay *display, int reason,
    const uint8_t *pixels, uint16_t width, uint16_t height)
{
    struct RastPort *rast_port = ((struct Window *)display->window)->RPort;
    int16_t x, y, right, bottom;

    if (!reason && display->zoom_feedback) {
        right = feedback_right(rast_port, width);
        bottom = (int16_t)(rast_port->TxHeight + 1);
        if (bottom >= height) bottom = height - 1;
        for (y = 0; y <= bottom; y++) {
            for (x = 0; x <= right; x++) {
                SetAPen(rast_port, pixels[(int32_t)y * width + x]);
                WritePixel(rast_port, x, y);
            }
        }
        display->zoom_feedback = 0;
        amiga_display_refresh_preview(display, width, height);
        amiga_display_refresh_iterations(display, width);
    } else if (reason) {
        display->zoom_feedback = reason;
        amiga_display_refresh_zoom_feedback(display, width);
    }
}

void amiga_display_iterations(AmigaDisplay *display, int visible,
    uint16_t value, const uint8_t *pixels, uint16_t width, uint16_t height)
{
    struct RastPort *rast_port = ((struct Window *)display->window)->RPort;
    int16_t left = iterations_left(rast_port, width);
    int16_t x, y;
    int16_t bottom = (int16_t)(rast_port->TxHeight + 1);

    if (!visible && display->iterations_active) {
        if (bottom >= height) bottom = height - 1;
        for (y = 0; y <= bottom; y++) {
            for (x = left; x < width; x++) {
                SetAPen(rast_port, pixels[(int32_t)y * width + x]);
                WritePixel(rast_port, x, y);
            }
        }
        display->iterations_active = 0;
        amiga_display_refresh_preview(display, width, height);
        amiga_display_refresh_zoom_feedback(display, width);
    } else if (visible) {
        display->iterations_value = value;
        display->iterations_active = 1;
        amiga_display_refresh_iterations(display, width);
    }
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

void amiga_display_draw_missing_row(AmigaDisplay *display, uint16_t row,
    const uint8_t *pixels, const uint8_t *valid, uint16_t width)
{
    (void)display; (void)row; (void)pixels; (void)valid; (void)width;
}

int amiga_display_pan_begin(AmigaDisplay *display, const uint8_t *pixels,
    uint16_t width, uint16_t height)
{
    (void)display; (void)pixels; (void)width; (void)height;
    return 0;
}

void amiga_display_pan_update(AmigaDisplay *display, int16_t dx, int16_t dy)
{
    (void)display; (void)dx; (void)dy;
}

void amiga_display_pan_end(AmigaDisplay *display)
{
    (void)display;
}

AmigaDisplayEvent amiga_display_poll(AmigaDisplay *display)
{
    (void)display;
    {
        AmigaDisplayEvent event = { AMIGA_DISPLAY_EVENT_NONE, 0, 0 };
        return event;
    }
}

void amiga_display_wait(AmigaDisplay *display)
{
    (void)display;
}

void amiga_display_clear(AmigaDisplay *display)
{
    (void)display;
}

void amiga_display_preview(AmigaDisplay *display, const ZoomRect *rect,
    const uint8_t *pixels, uint16_t width, uint16_t height)
{
    (void)display; (void)rect; (void)pixels; (void)width; (void)height;
}

void amiga_display_refresh_preview(AmigaDisplay *display, uint16_t width,
    uint16_t height)
{
    (void)display; (void)width; (void)height;
}

void amiga_display_iterations(AmigaDisplay *display, int visible,
    uint16_t value, const uint8_t *pixels, uint16_t width, uint16_t height)
{
    (void)display; (void)visible; (void)value; (void)pixels;
    (void)width; (void)height;
}

void amiga_display_refresh_iterations(AmigaDisplay *display, uint16_t width)
{
    (void)display; (void)width;
}

void amiga_display_zoom_feedback(AmigaDisplay *display, int reason,
    const uint8_t *pixels, uint16_t width, uint16_t height)
{
    (void)display; (void)reason; (void)pixels; (void)width; (void)height;
}

void amiga_display_refresh_zoom_feedback(AmigaDisplay *display, uint16_t width)
{
    (void)display; (void)width;
}

#endif
