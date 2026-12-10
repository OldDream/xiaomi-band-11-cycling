#ifndef RIDE_CARDS_H
#define RIDE_CARDS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum {
    RIDE_DISTANCE_METRIC = 5,
    RIDE_INSTANT_SPEED_METRIC = 19,
    RIDE_CARDS_SIZE = 84,
    RIDE_MAIN_METRIC_OFFSET = 12,
    RIDE_SPEED_METRIC_OFFSET = 48
};

enum ride_cards_result {
    RIDE_CARDS_NOT_FOUND = -2,
    RIDE_CARDS_INCOMPATIBLE = -1,
    RIDE_CARDS_ALREADY_SET = 0,
    RIDE_CARDS_UPDATED = 1
};

/*
 * The caller must own the live card list and execute on its owning UI task.
 * The buffer must contain the complete seven-record outdoor-cycling layout
 * observed on q66cn 4.100.179. A mismatched buffer is left untouched.
 */
enum ride_cards_result ride_cards_set_swapped(uint8_t *cards, size_t length,
                                             bool swapped);

#endif
