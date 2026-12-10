#include "canopus_module_entry.h"
#include "canopus_ui.h"
#include "ride_page_179.h"
#include "ride_start_179.h"

enum {
    POLL_INTERVAL_MS = 250,
    FIRMWARE_BUILD_ADDRESS = 0x0ca0a836
};

static const char target[] = "xiaomi-band-11-4.100.179";
static const char firmware_build[] = "user-4.100.179-cn-202609302100\n";
static int32_t timer_id = -1;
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
    return ride_start_prepare_179(ctx, &ride_memory_port);
}

static void apply_cards(void)
{
    enum ride_cards_result result = ride_page_swap_179(&ride_memory_port);
    if (result != RIDE_CARDS_NOT_FOUND) {
        last_result = result;
    }
}

static void refresh_on_ui(const struct canopus_context_v1 *ctx, void *data)
{
    (void)ctx;
    (void)data;
    if (active) {
        apply_cards();
    }
}

static void refresh(const struct canopus_context_v1 *ctx, int32_t id, void *data)
{
    (void)data;
    if (active && id == timer_id &&
        ride_page_is_outdoor_179(&ride_memory_port) && ride_page_present_179(&ride_memory_port)) {
        (void)ctx->ui->post(ctx, refresh_on_ui, NULL);
    }
}

static int32_t open_status(const struct canopus_context_v1 *ctx,
                           struct canopus_ui_context_v1 *ui, void *data)
{
    (void)data;
    static const char title[] = "实时速度";
    static const char waiting[] = "尚未找到户外骑行数据页。";
    static const char skipped[] = "上次检查时数据布局不匹配。请使用原厂默认骑行数据项。";
    static const char applied[] = "上次检查时实时速度已在骑行首页。";
    static const char fallback[] = "已启用兜底检查，首页可能稍后显示实时速度。";
    const struct canopus_ui_navigation_page_props_v1 page = {
        .struct_size = sizeof(page),
        .title = title,
        .title_len = sizeof(title) - 1
    };
    struct canopus_ui_text_props_v1 status = {
        .struct_size = sizeof(status),
        .text = waiting,
        .text_len = sizeof(waiting) - 1,
        .style = CANOPUS_UI_TEXT_BODY
    };
    if (last_result == RIDE_CARDS_INCOMPATIBLE) {
        status.text = skipped;
        status.text_len = sizeof(skipped) - 1;
    } else if (last_result != RIDE_CARDS_NOT_FOUND) {
        status.text = applied;
        status.text_len = sizeof(applied) - 1;
    }

    struct canopus_ui_tree_v1 *tree;
    int32_t rc = ctx->ui->tree_begin(ui, &tree);
    if (rc != CANOPUS_UI_OK) return rc;
    rc = ctx->ui->navigation_page(tree, 1, &page);
    if (rc == CANOPUS_UI_OK) rc = ctx->ui->text(tree, 2, &status);
    if (rc == CANOPUS_UI_OK && ride_start_degraded_179()) {
        status.text = fallback;
        status.text_len = sizeof(fallback) - 1;
        rc = ctx->ui->text(tree, 3, &status);
    }
    if (rc == CANOPUS_UI_OK) rc = ctx->ui->end(tree);
    if (rc == CANOPUS_UI_OK) return ctx->ui->tree_commit(tree);
    ctx->ui->tree_abort(tree);
    return rc;
}

static const struct canopus_ui_entry_v1 status_entry = {
    .struct_size = sizeof(status_entry),
    .label = "实时速度状态",
    .on_open = open_status
};

static int32_t activate(const struct canopus_context_v1 *ctx)
{
    if (timer_id >= 0) {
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
    ride_page_reset_179();
    last_result = RIDE_CARDS_NOT_FOUND;
    active = true;
    if (ctx->ui->set_entry != NULL && ctx->ui->tree_begin != NULL &&
        ctx->ui->tree_commit != NULL && ctx->ui->tree_abort != NULL &&
        ctx->ui->navigation_page != NULL && ctx->ui->text != NULL &&
        ctx->ui->end != NULL) {
        (void)ctx->ui->set_entry(ctx, &status_entry);
    }
    return 0;
}

static int32_t deactivate(const struct canopus_context_v1 *ctx)
{
    if (active && ctx->ui->set_entry != NULL) {
        (void)ctx->ui->set_entry(ctx, NULL);
    }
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
    .module_version = "0.1.5",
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
