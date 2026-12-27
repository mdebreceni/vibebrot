#ifndef ITERATION_CHOOSER_H
#define ITERATION_CHOOSER_H

#include <stdint.h>

#define ITERATION_MIN 10
#define ITERATION_MAX 100

typedef struct IterationChooser {
    uint16_t value;
    uint8_t active;
} IterationChooser;

void iteration_chooser_press(IterationChooser *chooser, uint16_t current,
    int direction);
uint16_t iteration_chooser_accept(IterationChooser *chooser);
void iteration_chooser_cancel(IterationChooser *chooser);

#endif
