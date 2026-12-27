#include "zoom.h"

static int32_t absolute(int32_t value)
{
    return value < 0 ? -value : value;
}

int zoom_rectangle(uint16_t width, uint16_t height, int16_t start_x,
    int16_t start_y, int16_t cursor_x, int16_t cursor_y, ZoomRect *rect)
{
    int32_t dx, dy, rect_width, rect_height, far_x, far_y;

    if (width < 2 || height < 2) return 0;
    dx = absolute((int32_t)cursor_x - start_x);
    dy = absolute((int32_t)cursor_y - start_y);
    if (dx == 0 && dy == 0) return 0;

    if (dx * height >= dy * width) {
        rect_width = dx;
        rect_height = (dx * height + width - 1) / width;
    } else {
        rect_height = dy;
        rect_width = (dy * width + height - 1) / height;
    }

    far_x = start_x + (cursor_x < start_x ? -rect_width : rect_width);
    far_y = start_y + (cursor_y < start_y ? -rect_height : rect_height);
    if (far_x < INT16_MIN || far_x > INT16_MAX ||
        far_y < INT16_MIN || far_y > INT16_MAX) return 0;
    rect->left = (int16_t)(far_x < start_x ? far_x : start_x);
    rect->right = (int16_t)(far_x > start_x ? far_x : start_x);
    rect->top = (int16_t)(far_y < start_y ? far_y : start_y);
    rect->bottom = (int16_t)(far_y > start_y ? far_y : start_y);
    return 1;
}

int zoom_apply(MandelbrotConfig *config, const ZoomRect *rect)
{
    int32_t x_span = config->x_max - config->x_min;
    int32_t y_span = config->y_max - config->y_min;
    int32_t x_min, x_max, y_min, y_max;

    if (rect->right <= rect->left || rect->bottom <= rect->top ||
        rect->right - rect->left >= config->width - 1 ||
        rect->bottom - rect->top >= config->height - 1) return ZOOM_NOT_SMALLER;
    x_min = config->x_min + (int32_t)((int64_t)x_span * rect->left / (config->width - 1));
    x_max = config->x_min + (int32_t)((int64_t)x_span * rect->right / (config->width - 1));
    y_min = config->y_min + (int32_t)((int64_t)y_span * rect->top / (config->height - 1));
    y_max = config->y_min + (int32_t)((int64_t)y_span * rect->bottom / (config->height - 1));
    if (x_max - x_min < config->width - 1 ||
        y_max - y_min < config->height - 1) return ZOOM_PRECISION_LIMIT;

    config->x_min = x_min;
    config->x_max = x_max;
    config->y_min = y_min;
    config->y_max = y_max;
    config->detailed_view = 1;
    return ZOOM_APPLIED;
}
