#ifndef RIDE_START_179_H
#define RIDE_START_179_H

#include "canopus_services.h"
#include "ride_page_179.h"

enum ride_start_event {
    RIDE_WAITING,
    RIDE_CALLBACK_UNAVAILABLE,
    RIDE_DRAW_MISSED,
    RIDE_FIRST_DRAW
};

enum ride_start_event ride_start_event_179(void);
int32_t ride_start_prepare_179(const struct canopus_context_v1 *ctx,
                                const struct ride_memory *memory);
int32_t ride_start_activate_179(const struct canopus_context_v1 *ctx,
                                const struct ride_memory *memory,
                                void (*swap)(void));
int32_t ride_start_deactivate_179(void);

#endif
