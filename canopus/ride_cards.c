#include "ride_cards.h"

enum {
    RECORD_SIZE = 12,
    RECORD_COUNT = 7,
    DISTANCE = 5,
    INSTANT_SPEED = 19,
    MAIN_METRIC = 1,
    SPEED_PAGE_METRIC = 4,
    METRIC_BEFORE_DRAW = 8,
    METRIC_AFTER_DRAW = 9
};

/* The four numeric metrics may transition from 8 to 9 independently
 * as the firmware draws their cards. The other words must match exactly. */
static const uint32_t original[RECORD_COUNT][3] = {
    { 4,            5,  4 },
    { DISTANCE,     METRIC_AFTER_DRAW, 10 },
    { 69,           6,  5 },
    { 72,           7,  6 },
    { INSTANT_SPEED, METRIC_AFTER_DRAW, 10 },
    { 68,           METRIC_AFTER_DRAW, 10 },
    { 20,           METRIC_AFTER_DRAW, 10 }
};

static uint32_t read_le32(const uint8_t *bytes)
{
    return (uint32_t)bytes[0] | ((uint32_t)bytes[1] << 8) |
           ((uint32_t)bytes[2] << 16) | ((uint32_t)bytes[3] << 24);
}

enum ride_cards_result ride_cards_set_swapped(uint8_t *cards, size_t length,
                                             bool swapped)
{
    if (cards == NULL || length != RECORD_SIZE * RECORD_COUNT) {
        return RIDE_CARDS_INCOMPATIBLE;
    }

    uint8_t *main = cards + MAIN_METRIC * RECORD_SIZE;
    uint8_t *speed = cards + SPEED_PAGE_METRIC * RECORD_SIZE;
    bool currently_swapped = read_le32(main) == INSTANT_SPEED;

    for (size_t i = 0; i < RECORD_COUNT; i++) {
        const uint8_t *record = cards + i * RECORD_SIZE;
        size_t source = i;
        if (currently_swapped && i == MAIN_METRIC) {
            source = SPEED_PAGE_METRIC;
        } else if (currently_swapped && i == SPEED_PAGE_METRIC) {
            source = MAIN_METRIC;
        }
        uint32_t state = read_le32(record + 4);
        uint32_t expected_state = original[i][1];
        bool before_draw = expected_state == METRIC_AFTER_DRAW && state == METRIC_BEFORE_DRAW;
        if (read_le32(record) != original[source][0] ||
            (state != expected_state && !before_draw) ||
            read_le32(record + 8) != original[i][2]) {
            return RIDE_CARDS_INCOMPATIBLE;
        }
    }

    if (currently_swapped == swapped) {
        return RIDE_CARDS_ALREADY_SET;
    }

    main[0] = swapped ? INSTANT_SPEED : DISTANCE;
    speed[0] = swapped ? DISTANCE : INSTANT_SPEED;
    return RIDE_CARDS_UPDATED;
}
