#include "ride_start_179.h"

enum {
    RIDE_STATE = 0x2008cca0,
    CREATE_SLOT = RIDE_STATE + 0x4c,
    CREATE_METHOD = 0x0c5be409,
    PAGE_FLAGS_SLOT = 0x20084ad0,
    PAGE_FLAGS_METHOD = 0x0c691831,
    PARAMETERS_OFFSET = 0x3c,
    PROVIDER_DRAW_EVENT = 8
};

typedef void (*create_fn)(uint32_t state, uint32_t view);
typedef void (*page_flags_fn)(uint32_t state, uint32_t flags);
/* The .179 dispatcher supplies an eight-byte result buffer in r0.
 * The host test checks forwarding; the ARM call site establishes the ABI. */
typedef void *(*provider_fn)(void *result, uint32_t provider,
                             uint32_t event, uint32_t parameters);

#ifdef RIDE179_HOST
extern void *ride179_host_provider_draw(void *result, uint32_t provider,
                                        uint32_t event, uint32_t parameters);
static const provider_fn original_provider = ride179_host_provider_draw;
#else
static const provider_fn original_provider = (provider_fn)RIDE_PROVIDER_DRAW_METHOD;
#endif

static const struct canopus_context_v1 *context;
static const struct ride_memory *memory_port;
static void (*apply_cards)(void);
static uintptr_t original_create;
static uintptr_t original_flags;
static int32_t create_hook = -1;
static int32_t flags_hook = -1;
static bool constructing;
static enum ride_start_event last_event;

static uint32_t word(const struct ride_memory *memory, uint32_t address)
{
    uint8_t bytes[4];
    if (!memory->read(memory->cookie, address, bytes, sizeof(bytes))) {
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
    /* The dispatcher supplies a live provider for this synchronous call.
     * A callback surviving an early return restores itself on its next call.
     * The module is resident through reboot so that forwarding remains valid. */
    if (!constructing ||
        (event == PROVIDER_DRAW_EVENT &&
         word(memory_port, RIDE_STATE + PARAMETERS_OFFSET) == parameters)) {
        bool restored = ride_page_replace_provider_draw_179(
            memory_port, provider, (uintptr_t)before_provider_draw, RIDE_PROVIDER_DRAW_METHOD);
        if (restored && constructing && word(memory_port, RIDE_STATE + PARAMETERS_OFFSET) == parameters &&
            ride_page_provider_179(memory_port) == provider) {
            last_event = RIDE_FIRST_DRAW;
            apply_cards();
        }
    }
    return original_provider(result, provider, event, parameters);
}

static void after_page_flags(uint32_t state, uint32_t flags)
{
    ((page_flags_fn)original_flags)(state, flags);
    if (!constructing || state != RIDE_STATE || flags != 0 || release_hook(&flags_hook) != 0) {
        return;
    }
    uint32_t provider = ride_page_provider_179(memory_port);
    if (provider != 0) {
        /* This object's slot has no Canopus hook record. Only the native
         * callback above may restore it, while the provider is live. */
        (void)ride_page_replace_provider_draw_179(
            memory_port, provider, RIDE_PROVIDER_DRAW_METHOD, (uintptr_t)before_provider_draw);
    }
}

static void create_ride(uint32_t state, uint32_t view)
{
    create_fn original = (create_fn)original_create;
    if (apply_cards == NULL || state != RIDE_STATE || constructing) {
        original(state, view);
        return;
    }

    constructing = true;
    if (flags_hook < 0 && word(memory_port, PAGE_FLAGS_SLOT) == PAGE_FLAGS_METHOD) {
        flags_hook = context->hook->install(context, PAGE_FLAGS_SLOT,
                                           (uintptr_t)after_page_flags,
                                           &original_flags, CANOPUS_HOOK_POINTER);
    }
    last_event = flags_hook < 0 ? RIDE_CALLBACK_UNAVAILABLE : RIDE_DRAW_MISSED;
    original(state, view);
    (void)release_hook(&flags_hook);
    constructing = false;
}

enum ride_start_event ride_start_event_179(void)
{
    return last_event;
}

int32_t ride_start_prepare_179(const struct canopus_context_v1 *ctx,
                                const struct ride_memory *memory)
{
    if (word(memory, CREATE_SLOT) != CREATE_METHOD ||
        (word(memory, PAGE_FLAGS_SLOT) != PAGE_FLAGS_METHOD &&
         (ctx->hook->is_hooked == NULL || ctx->hook->is_hooked(ctx, PAGE_FLAGS_SLOT) <= 0))) {
        return CANOPUS_SVC_ERR_UNSUPPORTED;
    }
    return 0;
}

int32_t ride_start_activate_179(const struct canopus_context_v1 *ctx,
                                const struct ride_memory *memory,
                                void (*swap)(void))
{
    if (create_hook >= 0 || flags_hook >= 0) {
        return CANOPUS_SVC_ERR_STATE;
    }
    context = ctx;
    memory_port = memory;
    apply_cards = swap;
    last_event = word(memory, PAGE_FLAGS_SLOT) == PAGE_FLAGS_METHOD
                     ? RIDE_WAITING : RIDE_CALLBACK_UNAVAILABLE;
    create_hook = context->hook->install(context, CREATE_SLOT, (uintptr_t)create_ride,
                                        &original_create, CANOPUS_HOOK_POINTER);
    return create_hook < 0 ? create_hook : 0;
}

int32_t ride_start_deactivate_179(void)
{
    /* Leave any callback still being unregistered in forwarding-only mode. */
    constructing = false;
    apply_cards = NULL;
    int32_t flags_result = release_hook(&flags_hook);
    int32_t create_result = release_hook(&create_hook);
    return flags_result != 0 ? flags_result : create_result;
}
