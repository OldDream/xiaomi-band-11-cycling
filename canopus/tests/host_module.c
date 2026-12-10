#include "ride_start_179.h"
#include "canopus_ui.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    STATE = 0x2008cca0, CREATE = STATE + 0x4c, FLAGS = 0x20084ad0,
    VIEW_ROOT = 0x200c8ac8, VIEW_KIND = 0x200c94e8,
    ROOT = 0x3c100000, PROVIDER = ROOT + 160, PARAMETERS = ROOT + 224,
    LAYOUT = ROOT + 272, CARDS = LAYOUT + 69, TIMER_ID = 7
};

enum constructor_path {
    DRAW, RETURN_AND_FREE, RETURN_WITH_LIVE_PROVIDER, SKIP_FLAGS,
    BAD_OWNER, STALE_PARAMETERS, FAIL_FLAGS, FAIL_REPLACE, FAIL_CREATE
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
static unsigned posts;
static canopus_timer_callback_t timer_callback;
static canopus_ui_task_fn pending;
static const struct canopus_ui_entry_v1 *status_entry;
static const char *status_text;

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
    assert(params == PARAMETERS + (path == STALE_PARAMETERS ? 4u : 0u));
    if (event == 8 || path == RETURN_WITH_LIVE_PROVIDER) {
        assert(provider_callback == RIDE_PROVIDER_DRAW_METHOD);
    }
    if (path == DRAW && event == 8) assert(heap[CARDS - ROOT + 12] == 19);
    const uint32_t values[] = {0x12345678, 0xabcdef01};
    memcpy(result, values, sizeof(values));
    return result;
}

static void invoke_provider(uint32_t event)
{
    uint32_t result[2];
    provider_fn callback = provider_callback == RIDE_PROVIDER_DRAW_METHOD ?
        ride179_host_provider_draw : (provider_fn)provider_callback;
    uint32_t parameters = PARAMETERS + (path == STALE_PARAMETERS ? 4u : 0u);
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
    if (path == BAD_OWNER) put(ROOT + 200, 0);
    if (flags_callback != 0) {
        ((void (*)(uint32_t, uint32_t))flags_callback)(state, 0);
    } else {
        native_flags(state, 0);
    }
    assert(flags_callback == 0);
    if (path == RETURN_AND_FREE) {
        free(heap);
        heap = NULL;
        page_exists = provider_live = false;
        mode = 0;
    } else if (path != RETURN_WITH_LIVE_PROVIDER) {
        invoke_provider(9);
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
    *slot = 0;
    return 0;
}

static int32_t timer_create(const struct canopus_context_v1 *ctx, uint32_t interval,
                            int periodic, canopus_timer_callback_t callback, void *data)
{
    (void)ctx;
    assert(interval == 250 && periodic && data == NULL);
    timer_callback = callback;
    return TIMER_ID;
}

static int32_t timer_handle(const struct canopus_context_v1 *ctx, int32_t id)
{
    (void)ctx;
    assert(id == TIMER_ID);
    return 0;
}

static int32_t post(const struct canopus_context_v1 *ctx, canopus_ui_task_fn callback, void *data)
{
    (void)ctx;
    assert(pending == NULL && data == NULL);
    pending = callback;
    posts++;
    return 0;
}

static int32_t set_entry(const struct canopus_context_v1 *ctx, const struct canopus_ui_entry_v1 *entry)
{
    (void)ctx;
    status_entry = entry;
    return 0;
}

static int32_t begin_tree(struct canopus_ui_context_v1 *ui, struct canopus_ui_tree_v1 **tree)
{
    (void)ui;
    *tree = NULL;
    return 0;
}

static int32_t page(struct canopus_ui_tree_v1 *tree, uint32_t key,
                    const struct canopus_ui_navigation_page_props_v1 *props)
{
    (void)tree;
    assert(key != 0 && props->title_len == strlen(props->title));
    return 0;
}

static int32_t text_node(struct canopus_ui_tree_v1 *tree, uint32_t key,
                         const struct canopus_ui_text_props_v1 *props)
{
    (void)tree;
    assert(key != 0 && props->text_len == strlen(props->text));
    status_text = props->text;
    return 0;
}

static int32_t finish_tree(struct canopus_ui_tree_v1 *tree)
{
    (void)tree;
    return 0;
}

static void abort_tree(struct canopus_ui_tree_v1 *tree)
{
    (void)tree;
    assert(false);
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
static const struct canopus_hook_obj hook_service = { .install = install, .uninstall = uninstall };
static const struct canopus_time_obj time_service = {
    .timer_create = timer_create, .timer_start = timer_handle, .timer_destroy = timer_handle
};
static const struct canopus_ui_obj ui_service = {
    .set_entry = set_entry, .post = post, .tree_begin = begin_tree, .navigation_page = page,
    .text = text_node, .end = finish_tree, .tree_commit = finish_tree, .tree_abort = abort_tree
};
static const struct canopus_services_v1 services = {
    .struct_size = sizeof(services),
    .group_version = { [CANOPUS_SVC_SYSTEM] = 1, [CANOPUS_SVC_TIME] = 1, [CANOPUS_SVC_HOOK] = 1 }
};
static const struct canopus_context_v1 ctx = {
    .struct_size = sizeof(ctx), .services = &services,
    .system = &system_service, .time = &time_service, .hook = &hook_service, .ui = &ui_service
};

static void construct(enum constructor_path next)
{
    path = next;
    ((void (*)(uint32_t, uint32_t))create_callback)(STATE, 77);
    assert(flags_callback == 0);
}

static void check_status(const char *expected)
{
    assert(status_entry && status_entry->on_open(&ctx, NULL, NULL) == 0);
    assert(strstr(status_text, expected) != NULL);
}

static void tick_and_dispatch(void)
{
    timer_callback(&ctx, TIMER_ID, NULL);
    assert(pending != NULL);
    pending(&ctx, NULL);
    pending = NULL;
}

int main(void)
{
    const struct canopus_module_descriptor_v1 *module = ride179_host_descriptor();
    assert(module->activate(&ctx) == 0 && create_callback != 0);
    assert(ride_page_swap_179(&ride_memory_port) == RIDE_CARDS_NOT_FOUND);
    check_status("尚未找到");
    timer_callback(&ctx, TIMER_ID, NULL);
    mode = 1;
    timer_callback(&ctx, TIMER_ID, NULL);
    assert(posts == 0 && writes == 0);

    construct(RETURN_AND_FREE);
    assert(replacements == 1 && writes == 0);
    assert(module->deactivate(&ctx) == 0 && replacements == 1);
    assert(module->activate(&ctx) == 0);

    construct(DRAW);
    assert(replacements == 3 && writes == 1);
    check_status("实时速度已在骑行首页");

    construct(SKIP_FLAGS);
    heap[CARDS - ROOT] = 42;
    tick_and_dispatch();
    assert(writes == 1);
    check_status("布局不匹配");
    page_begin();
    tick_and_dispatch();
    assert(writes == 2);
    tick_and_dispatch();
    assert(writes == 2);
    check_status("实时速度已在骑行首页");

    construct(RETURN_WITH_LIVE_PROVIDER);
    assert(replacements == 4);
    assert(module->deactivate(&ctx) == 0 && status_entry == NULL);
    assert(replacements == 4 && create_callback == 0);
    invoke_provider(9);
    assert(replacements == 5 && writes == 2);

    path = FAIL_CREATE;
    assert(module->activate(&ctx) == CANOPUS_SVC_ERR_NOMEM && create_callback == 0);
    path = DRAW;
    assert(module->activate(&ctx) == 0);
    const enum constructor_path skipped_paths[] = {
        BAD_OWNER, STALE_PARAMETERS, FAIL_FLAGS, FAIL_REPLACE
    };
    for (size_t i = 0; i < sizeof(skipped_paths) / sizeof(skipped_paths[0]); i++) {
        construct(skipped_paths[i]);
        assert(writes == 2);
    }
    construct(SKIP_FLAGS);
    timer_callback(&ctx, TIMER_ID, NULL);
    assert(pending != NULL);
    assert(module->deactivate(&ctx) == 0);
    free(heap);
    heap = NULL;
    page_exists = provider_live = false;
    pending(&ctx, NULL);
    assert(writes == 2);
    pending = NULL;
    puts("PASS: freed and retained providers, first draw, partial failures, stale ownership, fallback, queued stop, and status");
    return 0;
}
