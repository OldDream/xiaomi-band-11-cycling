#ifndef RIDE_PAGE_179_H
#define RIDE_PAGE_179_H

#include "ride_cards.h"

struct ride_memory {
    void *cookie;
    bool (*read)(void *cookie, uint32_t address, void *out, size_t count);
    bool (*write_ids)(void *cookie, uint32_t cards, uint8_t old_main, uint8_t old_speed,
                      uint8_t main, uint8_t speed);
};

/* Call on the serialized UI owner. The card address is valid only during this
 * call and is located again on every invocation. */
enum ride_cards_result ride_page_swap_179(const struct ride_memory *memory);

/* Borrow only during the native page constructor, before its first draw. */
uint32_t ride_page_provider_179(const struct ride_memory *memory);

#endif
