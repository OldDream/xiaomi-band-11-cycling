#include "ride_page_179.h"

enum {
    SPORTS_VIEW_ROOT = 0x200c8ac8,
    SPORTS_VIEW_KIND = 0x200c94e8,
    RIDE_VIEW_STATE = 0x2008cca0,
    OUTDOOR_RIDE_VIEW = 6,
    VIEW_STATE_OFFSET = 0x74,
    PROVIDER_DRAW_OFFSET = 8,
    PARAMETERS_OFFSET = 0x3c,
    LAYOUT_OFFSET = 0x20,
    CARDS_OFFSET = 69,
    FULL_AUDIT_TICKS = 16
};

/* Cache only numeric identities; never retain a heap pointer for dereference.
 * Every call resolves the live page again. Full validation remains mandatory
 * before writes; an unchanged swapped page gets an audit every four seconds. */
static uint32_t checked_address;
static unsigned audit_ticks;

void ride_page_reset_179(void)
{
    checked_address = 0;
    audit_ticks = 0;
}

static uint32_t word(const struct ride_memory *memory, uint32_t address)
{
    uint8_t bytes[4];
    if (!memory->read(memory->cookie, address, bytes, sizeof(bytes))) {
        return 0;
    }
    return (uint32_t)bytes[0] | ((uint32_t)bytes[1] << 8) |
           ((uint32_t)bytes[2] << 16) | ((uint32_t)bytes[3] << 24);
}

static bool heap_range(uint32_t address, uint32_t count)
{
    return address >= 0x3c000000u && address <= 0x3d000000u - count;
}

static bool heap_object(uint32_t address, uint32_t count)
{
    return (address & 3u) == 0u && heap_range(address, count);
}

static uint32_t view_root(const struct ride_memory *memory)
{
    uint32_t root = word(memory, SPORTS_VIEW_ROOT);
    if (!heap_object(root, 12)) {
        return 0;
    }

    uint32_t view = word(memory, root);
    if (!heap_object(view, VIEW_STATE_OFFSET + 4) ||
        word(memory, view + VIEW_STATE_OFFSET) != RIDE_VIEW_STATE) {
        return 0;
    }
    return root;
}

uint32_t ride_page_provider_179(const struct ride_memory *memory)
{
    static const uint32_t methods[] = {
        0x0c5b09f9, RIDE_PROVIDER_DRAW_METHOD, 0x0c5b0c95,
        0x0c5b4c99, 0x0c5b0d55, 0x0c5b0ab1
    };
    uint32_t root = view_root(memory);
    if (root == 0) {
        return 0;
    }
    uint32_t provider = word(memory, root + 8);
    if (!heap_object(provider, 28)) {
        return 0;
    }
    uint32_t owner = word(memory, provider);
    if (!heap_object(owner, 16) || word(memory, owner) != root) {
        return 0;
    }
    for (size_t i = 0; i < sizeof(methods) / sizeof(methods[0]); i++) {
        if (word(memory, provider + 4 + (uint32_t)i * 4) != methods[i]) {
            return 0;
        }
    }
    return view_root(memory) == root ? provider : 0;
}

bool ride_page_replace_provider_draw_179(const struct ride_memory *memory, uint32_t provider,
                                        uintptr_t expected, uintptr_t replacement)
{
    return heap_object(provider, PROVIDER_DRAW_OFFSET + 4) &&
           memory->replace_pointer(memory->cookie, provider + PROVIDER_DRAW_OFFSET,
                                   expected, replacement);
}

bool ride_page_present_179(const struct ride_memory *memory)
{
    return word(memory, SPORTS_VIEW_ROOT) != 0;
}

bool ride_page_is_outdoor_179(const struct ride_memory *memory)
{
    return word(memory, SPORTS_VIEW_KIND) == OUTDOOR_RIDE_VIEW;
}

static uint32_t locate(const struct ride_memory *memory)
{
    if (!ride_page_is_outdoor_179(memory) || view_root(memory) == 0) {
        return 0;
    }

    uint32_t parameters = word(memory, RIDE_VIEW_STATE + PARAMETERS_OFFSET);
    if (!heap_object(parameters, LAYOUT_OFFSET + 4) ||
        word(memory, parameters) != OUTDOOR_RIDE_VIEW) {
        return 0;
    }

    uint32_t layout = word(memory, parameters + LAYOUT_OFFSET);
    if (!heap_range(layout, CARDS_OFFSET + RIDE_CARDS_SIZE)) {
        return 0;
    }

    return layout + CARDS_OFFSET;
}

enum ride_cards_result ride_page_swap_179(const struct ride_memory *memory)
{
    uint32_t address = locate(memory);
    if (address == 0) {
        ride_page_reset_179();
        return RIDE_CARDS_NOT_FOUND;
    }

    if (address == checked_address &&
        word(memory, address + RIDE_MAIN_METRIC_OFFSET) == RIDE_INSTANT_SPEED_METRIC &&
        word(memory, address + RIDE_SPEED_METRIC_OFFSET) == RIDE_DISTANCE_METRIC &&
        ++audit_ticks < FULL_AUDIT_TICKS) {
        return RIDE_CARDS_ALREADY_SET;
    }
    ride_page_reset_179();
    uint8_t cards[RIDE_CARDS_SIZE];
    if (!memory->read(memory->cookie, address, cards, sizeof(cards))) {
        return RIDE_CARDS_INCOMPATIBLE;
    }
    uint8_t old_main = cards[RIDE_MAIN_METRIC_OFFSET];
    uint8_t old_speed = cards[RIDE_SPEED_METRIC_OFFSET];
    enum ride_cards_result change = ride_cards_set_swapped(cards, sizeof(cards), true);
    if (change != RIDE_CARDS_UPDATED) {
        if (change == RIDE_CARDS_ALREADY_SET) {
            checked_address = address;
        }
        return change;
    }

    if (locate(memory) != address ||
        !memory->write_ids(memory->cookie, address, old_main, old_speed,
                           cards[RIDE_MAIN_METRIC_OFFSET], cards[RIDE_SPEED_METRIC_OFFSET])) {
        return RIDE_CARDS_INCOMPATIBLE;
    }

    checked_address = address;
    return RIDE_CARDS_UPDATED;
}
