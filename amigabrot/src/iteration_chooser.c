#include "iteration_chooser.h"

void iteration_chooser_press(IterationChooser *chooser, uint16_t current,
    int direction)
{
    if (!chooser->active) {
        chooser->value = current;
        chooser->active = 1;
    } else if (direction > 0 && chooser->value < ITERATION_MAX) {
        chooser->value++;
    } else if (direction < 0 && chooser->value > ITERATION_MIN) {
        chooser->value--;
    }
}

uint16_t iteration_chooser_accept(IterationChooser *chooser)
{
    chooser->active = 0;
    return chooser->value;
}

void iteration_chooser_cancel(IterationChooser *chooser)
{
    chooser->active = 0;
}
