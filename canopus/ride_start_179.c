#include "ride_start_179.h"

enum {
    RIDE_STATE = 0x2008cca0,
    CREATE_SLOT = RIDE_STATE + 0x4c,
    CREATE_METHOD = 0x0c5be409,
    PAGE_FLAGS_SLOT = 0x20084ad0,
    PAGE_FLAGS_METHOD = 0x0c691831,
    PARAMETERS_OFFSET = 0x3c,
    PROVIDER_DRAW_OFFSET = 8,
    PROVIDER_DRAW_EVENT = 8
};

typedef void (*create_fn)(uint32_t state, uint32_t view);
typedef void (*page_flags_fn)(uint32_t state, uint32_t flags);
/* The native ABI passes its eight-byte result buffer explicitly in r0. */
typedef void *(*provider_fn)(void *result, uint32_t provider,
                             uint32_t event, uint32_t parameters);

static const struct canopus_context_v1 *context;
static const struct ride_memory *memory_port;
static uintptr_t original_create;
static uintptr_t original_flags;
static uintptr_t original_provider;
static int32_t create_hook = -1;
static int32_t flags_hook = -1;
static int32_t provider_hook = -1;
static uint32_t borrowed_provider;
static bool constructing;

static uint32_t word(uint32_t address)
{
    uint8_t bytes[4];
    if (!memory_port->read(memory_port->cookie, address, bytes, sizeof(bytes))) {
        return 0;
    }
    return (uint32_t)bytes[0] | ((uint32_t)bytes[1] << 8) |
           ((uint32_t)bytes[2] << 16) | ((uint32_t)bytes[3] << 24);
}

static int32_t release_hook(int32_t *id)
{
    if (*id < 0) {
        return 0;
    }
    int32_t result = context->hook->uninstall(context, *id);
    if (result == 0) {
        *id = -1;
    }
    return result;
}

static void *before_provider_draw(void *result, uint32_t provider,
                                   uint32_t event, uint32_t parameters)
{
    provider_fn original = (provider_fn)original_provider;
    if (constructing && provider == borrowed_provider && event == PROVIDER_DRAW_EVENT) {
        /* Release the heap slot before the native callback can use or free it. */
        if (release_hook(&provider_hook) == 0) {
            borrowed_provider = 0;
            if (word(RIDE_STATE + PARAMETERS_OFFSET) == parameters) {
                (void)ride_page_swap_179(memory_port);
            }
        }
    }
    return original(result, provider, event, parameters);
}

static void after_page_flags(uint32_t state, uint32_t flags)
{
    ((page_flags_fn)original_flags)(state, flags);
    if (!constructing || state != RIDE_STATE || flags != 0 || provider_hook >= 0) {
        return;
    }
    /* This shared setter is borrowed only until the constructor reaches it. */
    if (release_hook(&flags_hook) != 0) {
        return;
    }
    uint32_t provider = ride_page_provider_179(memory_port);
    if (provider == 0) {
        return;
    }
    provider_hook = context->hook->install(context, provider + PROVIDER_DRAW_OFFSET,
                                          (uintptr_t)before_provider_draw,
                                          &original_provider, CANOPUS_HOOK_POINTER);
    if (provider_hook >= 0) {
        borrowed_provider = provider;
    }
}

static void create_ride(uint32_t state, uint32_t view)
{
    if (constructing || state != RIDE_STATE) {
        ((create_fn)original_create)(state, view);
        return;
    }
    constructing = true;
    if (word(PAGE_FLAGS_SLOT) == PAGE_FLAGS_METHOD) {
        flags_hook = context->hook->install(context, PAGE_FLAGS_SLOT,
                                           (uintptr_t)after_page_flags,
                                           &original_flags, CANOPUS_HOOK_POINTER);
    }
    ((create_fn)original_create)(state, view);
    /* Native failure paths can return before the first draw. Keep no heap slot. */
    (void)release_hook(&provider_hook);
    (void)release_hook(&flags_hook);
    borrowed_provider = 0;
    constructing = false;
}

int32_t ride_start_prepare_179(const struct ride_memory *memory)
{
    uint32_t create;
    uint32_t flags;
    if (!memory->read(memory->cookie, CREATE_SLOT, &create, sizeof(create)) ||
        !memory->read(memory->cookie, PAGE_FLAGS_SLOT, &flags, sizeof(flags)) ||
        create != CREATE_METHOD || flags != PAGE_FLAGS_METHOD) {
        return CANOPUS_SVC_ERR_UNSUPPORTED;
    }
    return 0;
}

int32_t ride_start_activate_179(const struct canopus_context_v1 *ctx,
                                const struct ride_memory *memory)
{
    if (create_hook >= 0) {
        return CANOPUS_SVC_ERR_STATE;
    }
    context = ctx;
    memory_port = memory;
    create_hook = context->hook->install(context, CREATE_SLOT, (uintptr_t)create_ride,
                                        &original_create, CANOPUS_HOOK_POINTER);
    return create_hook < 0 ? create_hook : 0;
}

int32_t ride_start_deactivate_179(void)
{
    int32_t result = release_hook(&provider_hook);
    int32_t flags_result = release_hook(&flags_hook);
    int32_t create_result = release_hook(&create_hook);
    borrowed_provider = 0;
    constructing = false;
    if (result != 0) {
        return result;
    }
    return flags_result != 0 ? flags_result : create_result;
}
