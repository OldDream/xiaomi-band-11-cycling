#include "canopus_module_entry.h"
#include "ride_page_179.h"
#include "ride_start_179.h"

enum {
    POLL_INTERVAL_MS = 10,
    FIRMWARE_BUILD_ADDRESS = 0x0ca0a836
};

static const char target[] = "xiaomi-band-11-4.100.179";
static const char firmware_build[] = "user-4.100.179-cn-202609302100\n";
static int32_t timer_id = -1;
static bool active;

#ifdef RIDE179_HOST
extern const struct ride_memory ride_memory_port;
#else
static bool native_read(void *cookie, uint32_t address, void *out, size_t count)
{
    (void)cookie;
    const volatile uint8_t *source = (const volatile uint8_t *)(uintptr_t)address;
    uint8_t *destination = out;
    for (size_t i = 0; i < count; i++) {
        destination[i] = source[i];
    }
    return true;
}

static bool native_write_ids(void *cookie, uint32_t cards, uint8_t old_main, uint8_t old_speed,
                             uint8_t main, uint8_t speed)
{
    (void)cookie;
    volatile uint8_t *records = (volatile uint8_t *)(uintptr_t)cards;
    if (records[RIDE_MAIN_METRIC_OFFSET] != old_main ||
        records[RIDE_SPEED_METRIC_OFFSET] != old_speed) {
        return false;
    }
    records[RIDE_MAIN_METRIC_OFFSET] = main;
    records[RIDE_SPEED_METRIC_OFFSET] = speed;
    return true;
}

static const struct ride_memory ride_memory_port = {
    .read = native_read,
    .write_ids = native_write_ids
};
#endif

static bool same_bytes(const char *left, const char *right, size_t count)
{
    for (size_t i = 0; i < count; i++) {
        if (left[i] != right[i]) {
            return false;
        }
    }
    return true;
}

static bool same_target(const char *value)
{
    if (value == NULL) {
        return false;
    }
    for (size_t i = 0; i < sizeof(target); i++) {
        if (value[i] != target[i]) {
            return false;
        }
    }
    return true;
}

static int32_t prepare(const struct canopus_context_v1 *ctx)
{
    if (!canopus_services_has(ctx, CANOPUS_SVC_SYSTEM, 1) ||
        !canopus_services_has(ctx, CANOPUS_SVC_TIME, 1) ||
        !canopus_services_has(ctx, CANOPUS_SVC_HOOK, 1) ||
        ctx->hook->install == NULL || ctx->hook->uninstall == NULL ||
        ctx->struct_size < offsetof(struct canopus_context_v1, ui) + sizeof(ctx->ui) ||
        ctx->ui == NULL || ctx->ui->post == NULL ||
        !same_target(ctx->system->target_id(ctx)) ||
        ctx->system->is_safe_mode(ctx)) {
        return CANOPUS_SVC_ERR_UNSUPPORTED;
    }
    char observed[sizeof(firmware_build)];
    if (!ride_memory_port.read(ride_memory_port.cookie, FIRMWARE_BUILD_ADDRESS,
                               observed, sizeof(observed)) ||
        !same_bytes(observed, firmware_build, sizeof(observed))) {
        return CANOPUS_SVC_ERR_UNSUPPORTED;
    }
    return ride_start_prepare_179(&ride_memory_port);
}

static void refresh_on_ui(const struct canopus_context_v1 *ctx, void *data)
{
    (void)ctx;
    (void)data;
    if (active) {
        (void)ride_page_swap_179(&ride_memory_port);
    }
}

static void refresh(const struct canopus_context_v1 *ctx, int32_t id, void *data)
{
    (void)data;
    if (active && id == timer_id) {
        (void)ctx->ui->post(ctx, refresh_on_ui, NULL);
    }
}

static int32_t activate(const struct canopus_context_v1 *ctx)
{
    if (timer_id >= 0) {
        return CANOPUS_SVC_ERR_STATE;
    }

    int32_t result = prepare(ctx);
    if (result != 0) {
        return result;
    }

    result = ride_start_activate_179(ctx, &ride_memory_port);
    if (result != 0) {
        return result;
    }

    timer_id = ctx->time->timer_create(ctx, POLL_INTERVAL_MS, 1, refresh, NULL);
    if (timer_id < 0) {
        (void)ride_start_deactivate_179();
        return timer_id;
    }
    result = ctx->time->timer_start(ctx, timer_id);
    if (result != 0) {
        if (ctx->time->timer_destroy(ctx, timer_id) == 0) {
            timer_id = -1;
        }
        (void)ride_start_deactivate_179();
        return result;
    }
    active = true;
    return 0;
}

static int32_t deactivate(const struct canopus_context_v1 *ctx)
{
    active = false;
    int32_t result = ride_start_deactivate_179();
    if (timer_id >= 0) {
        int32_t timer_result = ctx->time->timer_destroy(ctx, timer_id);
        if (timer_result == 0) {
            timer_id = -1;
        }
        if (result == 0) {
            result = timer_result;
        }
    }
    /* The manager applies disable/remove on reboot. Stop new activity here
     * without trying to access a page from the teardown context. */
    return result;
}

static int32_t query(struct canopus_status_writer_v1 *writer)
{
    (void)writer;
    return 0;
}

static const struct canopus_module_descriptor_v1 descriptor = {
    .struct_size = sizeof(struct canopus_module_descriptor_v1),
    .abi_major = CANOPUS_ABI_MAJOR,
    .abi_minor = CANOPUS_ABI_MINOR,
    .flags = CANOPUS_FLAG_REQUIRES_UI_DISPATCHER,
    .module_id = "ride_card_swap",
    .module_version = "0.1.3",
    .build_id = "ride-card-swap-179",
    .target_id = "xiaomi-band-11-4.100.179",
    .prepare = prepare,
    .activate = activate,
    .deactivate = deactivate,
    .stop = deactivate,
    .query = query
};

#ifdef RIDE179_HOST
const struct canopus_module_descriptor_v1 *ride179_host_descriptor(void)
{
    return &descriptor;
}
#else
CANOPUS_MODULE_ENTRY(descriptor)
#endif
