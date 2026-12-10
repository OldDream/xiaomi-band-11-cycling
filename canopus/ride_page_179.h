#ifndef RIDE_PAGE_179_H
#define RIDE_PAGE_179_H

#include "ride_cards.h"

enum { RIDE_PROVIDER_DRAW_METHOD = 0x0c5ad24d };

struct ride_memory {
    void *cookie;
    bool (*read)(void *cookie, uint32_t address, void *out, size_t count);
    bool (*write_ids)(void *cookie, uint32_t cards, uint8_t old_main, uint8_t old_speed,
                      uint8_t main, uint8_t speed);
    bool (*replace_pointer)(void *cookie, uint32_t address,
                            uintptr_t expected, uintptr_t replacement);
};

void ride_page_reset_179(void);
bool ride_page_present_179(const struct ride_memory *memory);
bool ride_page_is_outdoor_179(const struct ride_memory *memory);

/* Call on the serialized UI owner. The card address is valid only during this
 * call and is located again on every invocation. */
enum ride_cards_result ride_page_swap_179(const struct ride_memory *memory);

/* Install only after resolving the live provider during native construction.
 * Restore only while the native dispatcher is calling that provider. */
uint32_t ride_page_provider_179(const struct ride_memory *memory);
bool ride_page_replace_provider_draw_179(const struct ride_memory *memory, uint32_t provider,
                                        uintptr_t expected, uintptr_t replacement);

#endif
