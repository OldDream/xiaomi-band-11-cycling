#include "ride_start_179.h"
#include "host_status.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    STATE = 0x2008cca0, CREATE = STATE + 0x4c, FLAGS = 0x20084ad0,
    VIEW_ROOT = 0x200c8ac8, VIEW_KIND = 0x200c94e8,
    ROOT = 0x3c100000, PROVIDER = ROOT + 160, PARAMETERS = ROOT + 224,
    LAYOUT = ROOT + 272, CARDS = LAYOUT + 69
};

enum constructor_path {
    DRAW, RETURN_AND_FREE, RETURN_WITH_LIVE_PROVIDER, SKIP_FLAGS,
    BAD_OWNER, STALE_PARAMETERS, STALE_THEN_DRAW, FAIL_FLAGS, FAIL_REPLACE, FAIL_CREATE,
    OTHER_SPORT, BAD_LAYOUT, ALREADY_SET, PASS_THROUGH
};

enum { HEAP_SIZE = 512 };
static uint8_t *heap;
static uint32_t mode;
static bool page_exists;
static bool provider_live;
static enum constructor_path path;
static uintptr_t create_callback;
static uintptr_t flags_callback;
static uintptr_t provider_callback;
static unsigned replacements;
static unsigned writes;
static unsigned full_reads;
static bool flags_registered;
static bool fail_write;
static bool fail_uninstall;
static bool stale_draw;
extern const struct canopus_module_descriptor_v1 *ride179_host_descriptor(void);

static void put(uint32_t address, uint32_t value)
{
    memcpy(heap + (address - ROOT), &value, sizeof(value));
}

static void page_begin(void)
{
    const uint32_t records[7][3] = {
        {4, 5, 4}, {5, 8, 10}, {69, 6, 5}, {72, 7, 6},
        {19, 9, 10}, {68, 8, 10}, {20, 9, 10}
    };
    const uint32_t methods[] = {
        0x0c5b09f9, RIDE_PROVIDER_DRAW_METHOD, 0x0c5b0c95,
        0x0c5b4c99, 0x0c5b0d55, 0x0c5b0ab1
    };
    free(heap);
    heap = calloc(1, HEAP_SIZE);
    assert(heap != NULL);
    put(ROOT, ROOT + 32);
    put(ROOT + 8, PROVIDER);
    put(ROOT + 32 + 0x74, STATE);
    put(PROVIDER, ROOT + 200);
    put(ROOT + 200, ROOT);
    put(PARAMETERS, 6);
    put(PARAMETERS + 0x20, LAYOUT);
    memcpy(heap + (PROVIDER - ROOT) + 4, methods, sizeof(methods));
    memcpy(heap + (CARDS - ROOT), records, sizeof(records));
    mode = 6;
    page_exists = provider_live = true;
    provider_callback = RIDE_PROVIDER_DRAW_METHOD;
}

static bool read_memory(void *cookie, uint32_t address, void *out, size_t size)
{
    (void)cookie;
    if (address == CARDS && size == RIDE_CARDS_SIZE) full_reads++;
    static const char firmware[] = "user-4.100.179-cn-202609302100\n";
    uint32_t value;
    switch (address) {
    case 0x0ca0a836:
        assert(size == sizeof(firmware));
        memcpy(out, firmware, size);
        return true;
    case CREATE: value = create_callback ? (uint32_t)create_callback : 0x0c5be409; break;
    case FLAGS: value = flags_callback ? (uint32_t)flags_callback : 0x0c691831; break;
    case VIEW_ROOT: value = page_exists ? ROOT : 0; break;
    case VIEW_KIND: value = mode; break;
    case STATE + 0x3c: value = page_exists ? PARAMETERS : 0; break;
    case PROVIDER + 8:
        assert(provider_live);
        value = (uint32_t)provider_callback;
        break;
    default:
        if (address < ROOT || size > HEAP_SIZE || address - ROOT > HEAP_SIZE - size) {
            return false;
        }
        memcpy(out, heap + (address - ROOT), size);
        return true;
    }
    assert(size == sizeof(value));
    memcpy(out, &value, sizeof(value));
    return true;
}

static bool write_ids(void *cookie, uint32_t address, uint8_t old_main, uint8_t old_speed,
                      uint8_t main, uint8_t speed)
{
    (void)cookie;
    assert(page_exists && address == CARDS);
    if (fail_write) return false;
    uint8_t *cards = heap + (CARDS - ROOT);
    assert(cards[12] == old_main && cards[48] == old_speed);
    assert(old_main == 5 && old_speed == 19 && main == 19 && speed == 5);
    cards[12] = main;
    cards[48] = speed;
    writes++;
    return true;
}

static bool replace_pointer(void *cookie, uint32_t address,
                            uintptr_t expected, uintptr_t replacement)
{
    (void)cookie;
    assert(provider_live && address == PROVIDER + 8);
    if (path == FAIL_REPLACE) return false;
    if (provider_callback != expected) return false;
    provider_callback = replacement;
    replacements++;
    return true;
}

const struct ride_memory ride_memory_port = {
    .read = read_memory, .write_ids = write_ids, .replace_pointer = replace_pointer
};

typedef void *(*provider_fn)(void *, uint32_t, uint32_t, uint32_t);

void *ride179_host_provider_draw(void *result, uint32_t provider, uint32_t event, uint32_t params)
{
    assert(provider_live && provider == PROVIDER && (event == 8 || event == 9));
    assert(params == PARAMETERS + ((path == STALE_PARAMETERS || stale_draw) ? 4u : 0u));
    if ((event == 8 && path != STALE_PARAMETERS && !stale_draw) || path == RETURN_WITH_LIVE_PROVIDER) {
        assert(provider_callback == RIDE_PROVIDER_DRAW_METHOD);
    }
    if ((path == DRAW || (path == STALE_THEN_DRAW && !stale_draw)) && event == 8 && !fail_write) {
        assert(heap[CARDS - ROOT + 12] == 19);
    }
    const uint32_t values[] = {0x12345678, 0xabcdef01};
    memcpy(result, values, sizeof(values));
    return result;
}

static void invoke_provider(uint32_t event)
{
    uint32_t result[2];
    provider_fn callback = provider_callback == RIDE_PROVIDER_DRAW_METHOD ?
        ride179_host_provider_draw : (provider_fn)provider_callback;
    uint32_t parameters = PARAMETERS + ((path == STALE_PARAMETERS || stale_draw) ? 4u : 0u);
    assert(callback(result, PROVIDER, event, parameters) == result);
    assert(result[0] == 0x12345678 && result[1] == 0xabcdef01);
}

static void native_flags(uint32_t state, uint32_t flags)
{
    assert(state == STATE && flags == 0);
}

static void native_create(uint32_t state, uint32_t view)
{
    assert(state == STATE && view == 77);
    page_begin();
    if (path == SKIP_FLAGS) return;
    if (path == OTHER_SPORT) mode = 7;
    if (path == BAD_LAYOUT) put(CARDS, 42);
    if (path == ALREADY_SET) {
        put(CARDS + 12, 19);
        put(CARDS + 48, 5);
    }
    if (path == BAD_OWNER) put(ROOT + 200, 0);
    if (flags_callback != 0) {
        ((void (*)(uint32_t, uint32_t))flags_callback)(state, 0);
    } else {
        native_flags(state, 0);
    }
    assert(flags_callback == 0 || flags_registered);
    if (path == RETURN_AND_FREE) {
        free(heap);
        heap = NULL;
        page_exists = provider_live = false;
        mode = 0;
    } else if (path != RETURN_WITH_LIVE_PROVIDER) {
        invoke_provider(9);
        if (path == STALE_THEN_DRAW) {
            stale_draw = true;
            invoke_provider(8);
            assert(provider_callback != RIDE_PROVIDER_DRAW_METHOD);
            stale_draw = false;
        }
        invoke_provider(8);
    }
}

static int32_t install(const struct canopus_context_v1 *ctx, uintptr_t address,
                       uintptr_t replacement, uintptr_t *original, canopus_hook_type_t type)
{
    (void)ctx;
    assert(type == CANOPUS_HOOK_POINTER);
    if (address == CREATE) {
        assert(create_callback == 0);
        if (path == FAIL_CREATE) return CANOPUS_SVC_ERR_NOMEM;
        create_callback = replacement;
        *original = (uintptr_t)native_create;
        return 0;
    }
    assert(address == FLAGS && flags_callback == 0);
    if (path == FAIL_FLAGS) return CANOPUS_SVC_ERR_NOMEM;
    flags_callback = replacement;
    *original = (uintptr_t)native_flags;
    return 1;
}

static int32_t uninstall(const struct canopus_context_v1 *ctx, int32_t id)
{
    (void)ctx;
    assert(id == 0 || id == 1);
    uintptr_t *slot = id == 0 ? &create_callback : &flags_callback;
    assert(*slot != 0);
    if (fail_uninstall) return CANOPUS_SVC_ERR_STATE;
    *slot = 0;
    return 0;
}

static const char *target_id(const struct canopus_context_v1 *ctx)
{
    (void)ctx;
    return "xiaomi-band-11-4.100.179";
}

static int safe_mode(const struct canopus_context_v1 *ctx)
{
    (void)ctx;
    return 0;
}

static const struct canopus_system_obj system_service = { .target_id = target_id, .is_safe_mode = safe_mode };
static int is_hooked(const struct canopus_context_v1 *context, uintptr_t slot)
{
    (void)context;
    return slot == FLAGS && flags_registered;
}

static const struct canopus_hook_obj hook_service = { .install = install, .uninstall = uninstall, .is_hooked = is_hooked };
static const struct canopus_ui_obj ui_service = {
    .set_entry = set_entry, .tree_begin = begin_tree, .navigation_page = page,
    .text = text_node, .end = finish_tree, .tree_commit = finish_tree, .tree_abort = abort_tree
};
static const struct canopus_services_v1 services = {
    .struct_size = sizeof(services),
    .group_version = { [CANOPUS_SVC_SYSTEM] = 1, [CANOPUS_SVC_HOOK] = 1 }
};
static const struct canopus_context_v1 ctx = {
    .struct_size = sizeof(ctx), .services = &services,
    .system = &system_service, .hook = &hook_service, .ui = &ui_service
};

static void construct(enum constructor_path next)
{
    path = next;
    ((void (*)(uint32_t, uint32_t))create_callback)(STATE, 77);
    assert(flags_callback == 0 || flags_registered);
}

int main(void)
{
    const struct canopus_module_descriptor_v1 *module = ride179_host_descriptor();
    assert(strcmp((const char *)module->module_version, "0.1.7") == 0);
    struct canopus_context_v1 incomplete = ctx;
    incomplete.hook = NULL;
    assert(module->activate(&incomplete) == CANOPUS_SVC_ERR_UNSUPPORTED);
    /* No time service and no UI post function are provided by this host. */
    assert(module->activate(&ctx) == 0 && create_callback != 0);
    assert(module->activate(&ctx) == CANOPUS_SVC_ERR_STATE);
    expect_status(&ctx, "等待户外骑行");
    assert(writes == 0 && full_reads == 0);

    construct(RETURN_AND_FREE);
    assert(replacements == 1 && writes == 0);
    assert(module->deactivate(&ctx) == 0 && replacements == 1);
    assert(module->activate(&ctx) == 0);
    construct(DRAW);
    assert(replacements == 3 && full_reads == 1 && writes == 1);
    expect_status(&ctx, "首绘已触发");
    invoke_provider(8);
    invoke_provider(9);
    assert(full_reads == 1 && writes == 1);

    construct(SKIP_FLAGS);
    expect_status(&ctx, "未收到有效首绘");
    assert(writes == 1);
    construct(RETURN_WITH_LIVE_PROVIDER);
    assert(replacements == 4);
    assert(module->deactivate(&ctx) == 0 && status_entry == NULL);
    assert(replacements == 4 && create_callback == 0);
    invoke_provider(9);
    assert(replacements == 5 && writes == 1);
    path = FAIL_CREATE;
    assert(module->activate(&ctx) == CANOPUS_SVC_ERR_NOMEM && create_callback == 0);
    path = DRAW;
    assert(module->activate(&ctx) == 0);
    const enum constructor_path skipped_paths[] = {
        BAD_OWNER, STALE_PARAMETERS, FAIL_FLAGS, FAIL_REPLACE
    };
    for (size_t i = 0; i < sizeof(skipped_paths) / sizeof(skipped_paths[0]); i++) {
        construct(skipped_paths[i]);
        assert(writes == 1);
        if (skipped_paths[i] == STALE_PARAMETERS) {
            assert(provider_callback != RIDE_PROVIDER_DRAW_METHOD);
            invoke_provider(9);
            assert(provider_callback == RIDE_PROVIDER_DRAW_METHOD);
        }
    }

    construct(STALE_THEN_DRAW);
    assert(writes == 2 && full_reads == 2);
    construct(OTHER_SPORT);
    assert(writes == 2 && full_reads == 2);
    construct(BAD_LAYOUT);
    expect_status(&ctx, "布局不匹配");
    construct(ALREADY_SET);
    expect_status(&ctx, "实时速度已在首页");
    assert(writes == 2);
    fail_write = true;
    construct(DRAW);
    expect_status(&ctx, "写入失败");
    fail_write = false;
    assert(writes == 2);
    /* Only the next native page creation can retry, even at the same address. */
    construct(DRAW);
    assert(writes == 3);
    assert(module->deactivate(&ctx) == 0);

    flags_callback = (uintptr_t)native_flags;
    assert(module->activate(&ctx) == CANOPUS_SVC_ERR_UNSUPPORTED);
    flags_registered = true;
    assert(module->activate(&ctx) == 0);
    expect_status(&ctx, "回调不可用");
    construct(SKIP_FLAGS);
    assert(writes == 3 && flags_callback == (uintptr_t)native_flags);
    expect_status(&ctx, "回调不可用");
    flags_callback = 0;
    flags_registered = false;
    construct(DRAW);
    assert(writes == 4);
    expect_status(&ctx, "首绘已触发");
    flags_callback = (uintptr_t)native_flags;
    flags_registered = true;
    construct(FAIL_FLAGS);
    expect_status(&ctx, "回调不可用");
    assert(writes == 4 && flags_callback == (uintptr_t)native_flags);
    assert(module->deactivate(&ctx) == 0 && status_entry == NULL);
    assert(create_callback == 0 && flags_callback == (uintptr_t)native_flags);
    flags_callback = 0;
    flags_registered = false;
    assert(module->activate(&ctx) == 0);
    fail_uninstall = true;
    assert(module->deactivate(&ctx) == CANOPUS_SVC_ERR_STATE && !status_entry);
    unsigned previous = replacements;
    construct(PASS_THROUGH);
    assert(writes == 4 && replacements == previous && heap[CARDS - ROOT + 12] == 5);
    fail_uninstall = false;
    assert(module->stop(&ctx) == 0 && create_callback == 0);
    free(heap);
    puts("PASS: first draw only, no timer or UI job, stale draw, page reuse, failures, conflicts, cleanup and status");
    return 0;
}
