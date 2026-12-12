#include "canopus_module_entry.h"
#include "ride_status.h"
#include "ride_page_179.h"
#include "ride_start_179.h"

enum {
    FIRMWARE_BUILD_ADDRESS = 0x0ca0a836
};

static const char target[] = "xiaomi-band-11-4.100.179";
static const char firmware_build[] = "user-4.100.179-cn-202609302100\n";
static bool active;
static enum ride_cards_result last_result = RIDE_CARDS_NOT_FOUND;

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

static bool native_replace_pointer(void *cookie, uint32_t address,
                                   uintptr_t expected, uintptr_t replacement)
{
    (void)cookie;
    volatile uintptr_t *slot = (volatile uintptr_t *)(uintptr_t)address;
    if (*slot != expected) {
        return false;
    }
    *slot = replacement;
    return true;
}

static const struct ride_memory ride_memory_port = {
    .read = native_read,
    .write_ids = native_write_ids,
    .replace_pointer = native_replace_pointer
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
        !canopus_services_has(ctx, CANOPUS_SVC_HOOK, 1) ||
        ctx->system == NULL || ctx->system->target_id == NULL || ctx->system->is_safe_mode == NULL ||
        ctx->hook == NULL || ctx->hook->install == NULL || ctx->hook->uninstall == NULL ||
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
    return ride_start_prepare_179(ctx, &ride_memory_port);
}

static void apply_cards(void)
{
    last_result = ride_page_swap_179(&ride_memory_port);
}

static const char *status_message(void)
{
    switch (ride_start_event_179()) {
    case RIDE_WAITING:
        return "等待户外骑行首页首次绘制。";
    case RIDE_CALLBACK_UNAVAILABLE:
        return "页面回调不可用，未交换速度与里程。";
    case RIDE_DRAW_MISSED:
        return "页面已创建，未收到有效首绘。";
    case RIDE_FIRST_DRAW:
        break;
    }
    switch (last_result) {
    case RIDE_CARDS_UPDATED:
        return "骑行首绘已触发，速度和里程已交换。";
    case RIDE_CARDS_ALREADY_SET:
        return "骑行首绘时，实时速度已在首页。";
    case RIDE_CARDS_INCOMPATIBLE:
        return "骑行首绘时布局不匹配或写入失败，已跳过。";
    default:
        return "骑行首绘时未找到户外骑行数据页。";
    }
}

static int32_t open_status(const struct canopus_context_v1 *ctx,
                           struct canopus_ui_context_v1 *ui, void *data)
{
    (void)data;
    return ride_status_page(ctx, ui, "实时速度", status_message());
}

static const struct canopus_ui_entry_v1 status_entry = {
    .struct_size = sizeof(status_entry),
    .label = "实时速度状态",
    .on_open = open_status
};

static int32_t activate(const struct canopus_context_v1 *ctx)
{
    if (active) {
        return CANOPUS_SVC_ERR_STATE;
    }

    int32_t result = prepare(ctx);
    if (result != 0) {
        return result;
    }

    result = ride_start_activate_179(ctx, &ride_memory_port, apply_cards);
    if (result != 0) {
        return result;
    }

    active = true;
    ride_status_register(ctx, &status_entry);
    return 0;
}

static int32_t deactivate(const struct canopus_context_v1 *ctx)
{
    if (active) {
        ride_status_register(ctx, NULL);
        active = false;
    }
    return ride_start_deactivate_179();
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
    .module_version = "0.1.7",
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
