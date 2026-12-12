#include "canopus_module_entry.h"
#include "../ride_end_reminder/host_adapter.h"
#include "host_status.h"
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

enum {
    BASE = 0x3c000000, ROOT = BASE, VIEW = BASE + 0x100, REM = BASE + 0x200,
    PARAM = BASE + 0x300, SCREEN = BASE + 0x500, CONTENT = BASE + 0x600,
    ATTR = BASE + 0x700, ARRAY = BASE + 0x800, IMAGE = BASE + 0x900,
    TITLE = BASE + 0xa00, QUESTION = BASE + 0xb00, TEXT = BASE + 0xc00,
    BUTTON = BASE + 0xd00, LABEL = BASE + 0x1000, LAYER = BASE + 0x1500
};
static unsigned char heap[0x1800];
static uint32_t slot = REM, sport = 6, root = ROOT;
static uint16_t kind = 0x3b;
static unsigned posts, writes, layouts, heap_reads;
static unsigned word_reads, kind_reads;
static int lefts[3], widths[3], heights[3], tops[3];
static unsigned radius[3][2];
static int bottom_padding;
static int title_top, title_height;
static uint32_t title_opacity;
enum {
    CLICKABLE = 1u << 1, SCROLLABLE = 1u << 4, ELASTIC = 1u << 5,
    MOMENTUM = 1u << 6, FLOATING = 1u << 18
};
static void (*creation_event)(void *);
static uint32_t layer = LAYER;
static bool fail_registration;
static bool fail_remove;
static unsigned subscriptions;
static canopus_ui_task_fn queued;
static void *queued_data;
static int post_error;
static const char firmware[] = "user-4.100.179-cn-202609302100\n";
static const char question[] = "您已经结束运动了吗？";
static bool bad_firmware;
static bool replace_slot_during_layout;

static void put(uint32_t address, uint32_t value)
{
    assert(address >= BASE && address + 4 <= BASE + sizeof(heap));
    memcpy(heap + (address - BASE), &value, 4);
}

char reminder_host_byte(uintptr_t address)
{
    if (address >= 0x0ca0a836 && address < 0x0ca0a836 + sizeof(firmware)) {
        return bad_firmware ? '!' : firmware[address - 0x0ca0a836];
    }
    if (address >= BASE && address < BASE + sizeof(heap)) {
        return (char)heap[address - BASE];
    }
    return *(const char *)address;
}

uint32_t word(uint32_t address)
{
    ++word_reads;
    switch (address) {
    case 0x200d2478:
        return layer;
    case 0x20096038:
        return slot;
    case 0x200c94e8:
        return sport;
    case 0x200c8ac8:
        return root;
    default: {
        assert(address >= BASE && address + 4 <= BASE + sizeof(heap));
        ++heap_reads;
        uint32_t value;
        memcpy(&value, heap + (address - BASE), sizeof(value));
        return value;
    }
    }
}

uint16_t halfword(uint32_t address)
{
    if (address == 0x2008d604) {
        ++kind_reads;
        return kind;
    }
    assert(address >= BASE && address + 2 <= BASE + sizeof(heap));
    ++heap_reads;
    uint16_t value;
    memcpy(&value, heap + (address - BASE), sizeof(value));
    return value;
}

static int button_index(uint32_t object)
{
    assert(object >= BUTTON && object <= BUTTON + 0x200 && (object - BUTTON) % 0x100 == 0);
    return (int)((object - BUTTON) / 0x100);
}

void set_style(uint32_t object, uint32_t property, uint32_t value, uint32_t selector)
{
    if (object == CONTENT) {
        assert(property == 17 && selector == 0);
        bottom_padding = (int)value;
    } else if (object == TITLE) {
        assert(property == 95 && selector == 0);
        title_opacity = value;
    } else if (property == 12) {
        assert(selector == 0 || selector == 0x20);
        radius[button_index(object)][selector == 0x20] = value;
    }
    ++writes;
}

void align(uint32_t object, uint32_t mode, int32_t x, int32_t y)
{
    assert(mode == 2 && x == 0);
    ++writes;
    if (object == QUESTION) {
        assert(y == 22);
    } else if (object == TITLE) {
        title_top = y;
    } else {
        int index = button_index(object);
        lefts[index] = 0;
        tops[index] = y;
    }
}

void set_size(uint32_t object, int32_t width, int32_t height)
{
    if (object == TITLE) {
        assert(width == 212);
        title_height = height;
        ++writes;
        return;
    }
    int index = button_index(object);
    widths[index] = width;
    heights[index] = height;
    ++writes;
}

void add_flags(uint32_t object, uint32_t flags)
{
    put(object + 0x2c, word(object + 0x2c)|flags);
    ++writes;
}

void clear_flags(uint32_t object, uint32_t flags)
{
    assert(object == CONTENT && flags == (ELASTIC | MOMENTUM));
    put(object + 0x2c, word(object + 0x2c) & ~flags);
    ++writes;
}

void update_layout(uint32_t object)
{
    assert(object == CONTENT);
    assert(bottom_padding == 0);
    assert(tops[2] + heights[2] + bottom_padding == 520);
    assert(word(CONTENT + 0x2c) == (SCROLLABLE | CLICKABLE));
    assert(title_opacity == 0 && title_top == 520 && title_height == 1);
    assert((word(TITLE + 0x2c) & (1u | FLOATING)) == 0);
    assert(word(QUESTION + 0x2c) == FLOATING);
    for (int i = 0; i < 3; ++i) {
        assert(radius[i][0] == 0 && radius[i][1] == 0);
        uint32_t flags = word(BUTTON + 0x100 * i + 0x2c);
        assert(flags == (CLICKABLE | FLOATING));
    }
    ++writes;
    ++layouts;
    if (replace_slot_during_layout) {
        slot = REM + 0x40;
    }
}

uint32_t resolve_font(uint32_t native_style)
{
    assert(native_style == 0x200c46f0 || native_style == 0x200c4730);
    return BASE + 0x1400;
}

void set_button_background(uint32_t object, uint32_t rgb)
{
    (void)button_index(object);
    assert(rgb);
    ++writes;
}

static void object(uint32_t address, uint32_t class_id, uint32_t parent)
{
    put(address, class_id);
    put(address + 4, parent);
}

static void children(uint32_t object, uint32_t attributes, uint32_t child_array, unsigned count)
{
    put(object + 8, attributes);
    put(attributes, child_array);
    put(attributes + 0x30, count);
}

static void build(void)
{
    memset(heap, 0, sizeof(heap));
    memset(radius, 0xff, sizeof(radius));
    bottom_padding = 20;
    title_top = 140;
    title_height = 37;
    title_opacity = 255;
    slot = REM;
    sport = 6;
    kind = 0x3b;
    root = ROOT;
    put(ROOT, VIEW);
    put(VIEW + 0x74, 0x2008cca0);
    object(REM, 0x000f003b, SCREEN);
    put(REM + 8, PARAM);
    put(REM + 0x34, 0x0c5cb3f1);
    put(PARAM, 0x3b);
    put(PARAM + 0x154, 6);
    object(LAYER, 0x2ca3b9f4, 0);
    object(SCREEN, 0x2ca3ba18, LAYER);
    put(SCREEN + 0x18, 0xf003b);
    children(SCREEN, ATTR, ARRAY, 1);
    put(ARRAY, CONTENT);
    object(CONTENT, 0x2ca3bbec, SCREEN);
    put(CONTENT + 0x2c, CLICKABLE | SCROLLABLE | ELASTIC | MOMENTUM);
    children(CONTENT, ATTR + 0x40, ARRAY + 0x40, 6);
    object(IMAGE, 0x2ca12e7c, CONTENT);
    object(TITLE, 0x2ca159b4, CONTENT);
    object(QUESTION, 0x2ca159b4, CONTENT);
    put(QUESTION + 0x34, TEXT);
    memcpy(heap + (TEXT - BASE), question, sizeof(question));
    put(ARRAY + 0x40, IMAGE);
    put(ARRAY + 0x44, TITLE);
    put(ARRAY + 0x48, QUESTION);
    for (unsigned i = 0; i < 3; i++) {
        uint32_t button = BUTTON + 0x100 * i;
        uint32_t label = LABEL + 0x100 * i;
        object(button, 0x2ca3be2c, CONTENT);
        put(button + 0x2c, CLICKABLE);
        object(label, 0x2ca3be08, button);
        put(button + 0x34, label);
        /* Native action identities must survive layout, including the first layout. */
        put(button + 0x20, 0xabc000 + i);
        put(ARRAY + 0x4c + 4 * i, button);
        lefts[i] = 32;
        widths[i] = 148;
        heights[i] = 72;
        tops[i] = 268 + (int)i * 80;
    }
}

void *add_event(uint32_t object, void (*cb)(void *), uint32_t code, void *data)
{
    assert(object == LAYER && code == 0x26 && !data && !creation_event);
    if (fail_registration) return NULL;
    creation_event = cb;
    ++subscriptions;
    return &creation_event;
}

int remove_event(uint32_t object, void (*cb)(void *))
{
    assert(object == LAYER && creation_event == cb);
    if (fail_remove) return 0;
    creation_event = NULL;
    return 1;
}

static int32_t post(const struct canopus_context_v1 *context, canopus_ui_task_fn callback, void *user_data)
{
    (void)context;
    ++posts;
    if (post_error) {
        return post_error;
    }
    assert(!queued);
    queued = callback;
    queued_data = user_data;
    return 0;
}

static const char *target(const struct canopus_context_v1 *context)
{
    (void)context;
    return "xiaomi-band-11-4.100.179";
}

static int safe(const struct canopus_context_v1 *context)
{
    (void)context;
    return 0;
}

static const struct canopus_system_obj system_service = {
    .target_id = target,
    .is_safe_mode = safe
};
static const struct canopus_ui_obj ui_service = {
    .post = post, .set_entry = set_entry, .tree_begin = begin_tree, .navigation_page = page,
    .text = text_node, .end = finish_tree, .tree_commit = finish_tree, .tree_abort = abort_tree
};
static const struct canopus_services_v1 services = {
    .struct_size = sizeof(services),
    .group_version = {
        [CANOPUS_SVC_SYSTEM] = 1
    }
};
static const struct canopus_context_v1 ctx = {
    .struct_size = sizeof(ctx),
    .services = &services,
    .system = &system_service,
    .ui = &ui_service
};

extern const struct canopus_module_descriptor_v1 *reminder_host_descriptor(void);

static void created(uint32_t parent, uint32_t child)
{
    uint32_t event[] = {LAYER, parent, 0x26, 0, child};
    assert(creation_event);
    creation_event(event);
}

static void last_label_created(void)
{
    created(BUTTON + 0x200, LABEL + 0x200);
}

static void dispatch(void)
{
    assert(queued);
    canopus_ui_task_fn callback = queued;
    void *user_data = queued_data;
    queued = NULL;
    callback(&ctx, user_data);
}

/* Child order and callbacks stay native: end, pause, ignore. */
enum native_action { END_ACTION, PAUSE_ACTION, IGNORE_ACTION };

static int hit(int x, int y)
{
    for (int index = 0; index < 3; index++) {
        if (x >= lefts[index] && x < lefts[index] + widths[index] &&
            y >= tops[index] && y < tops[index] + heights[index]) {
            return index;
        }
    }
    return -1;
}

static void actions(void)
{
    for (unsigned index = 0; index < 3; index++) {
        assert(word(BUTTON + 0x100 * index + 0x20) == 0xabc000 + index);
    }
}

int main(void)
{
    const struct canopus_module_descriptor_v1 *module = reminder_host_descriptor();
    assert(strcmp((const char *)module->module_version, "0.1.7") == 0);
    build();
    struct canopus_context_v1 incomplete = ctx;
    incomplete.system = NULL;
    assert(module->activate(&incomplete) == CANOPUS_SVC_ERR_UNSUPPORTED);
    bad_firmware = true;
    assert(module->activate(&ctx) == CANOPUS_SVC_ERR_UNSUPPORTED);
    bad_firmware = false;
    layer = 0;
    assert(module->activate(&ctx) == CANOPUS_SVC_ERR_UNSUPPORTED);
    layer = LAYER;
    fail_registration = true;
    assert(module->activate(&ctx) == CANOPUS_SVC_ERR_NOMEM && !creation_event);
    fail_registration = false;
    assert(module->activate(&ctx) == 0);
    assert(module->activate(&ctx) == CANOPUS_SVC_ERR_STATE && subscriptions == 1);
    expect_status(&ctx, "等待户外骑行");
    assert(!queued && !posts && !writes);

    /* Reject other reminder kinds before reading the layer, sport or object tree. */
    kind = 0x3c;
    unsigned words_before = word_reads, kinds_before = kind_reads, heap_before = heap_reads;
    for (unsigned i = 0; i < 10000; ++i) {
        last_label_created();
    }
    assert(kind_reads - kinds_before == 10000);
    assert(word_reads == words_before && heap_reads == heap_before);
    assert(!queued && !posts && !writes);
    kind = 0x3b;
    layer = 0;
    last_label_created();
    assert(!queued && !posts && !writes);
    layer = LAYER;

    /* Bubble the native sequence. The final label is linked after creation. */
    created(LAYER, SCREEN);
    created(SCREEN, CONTENT);
    created(CONTENT, IMAGE);
    created(CONTENT, TITLE);
    created(CONTENT, QUESTION);
    for (unsigned i = 0; i < 3; ++i) {
        uint32_t button = BUTTON + 0x100 * i;
        uint32_t label = LABEL + 0x100 * i;
        put(button + 0x34, 0);
        created(CONTENT, button);
        assert(posts == 0);
        created(button, label);
        put(button + 0x34, label);
        assert(posts == (i == 2 ? 1u : 0u));
    }
    assert(queued && posts == 1 && writes == 0);
    actions();
    assert(hit(106, 300) == END_ACTION);
    assert(hit(31, 300) == -1 && hit(180, 300) == -1);
    assert(hit(106, 340) == -1 && hit(106, 347) == -1);
    assert(hit(106, 348) == PAUSE_ACTION && hit(106, 428) == IGNORE_ACTION);
    assert(hit(105, 491) == IGNORE_ACTION);
    assert(tops[IGNORE_ACTION] + heights[IGNORE_ACTION] + bottom_padding == 520);
    for (int index = 0; index < 20; index++) {
        last_label_created();
    }
    assert(posts == 1);
    dispatch();
    assert(layouts == 1);
    for (int i = 0; i < 3; i++) {
        assert(widths[i] == 212 && heights[i] == (i == IGNORE_ACTION ? 156 : 122));
        assert(tops[i] == 104 + 130 * i);
    }

    /* At x = 106, y = 300 the first completed layout selects native pause (button 1). */
    assert(hit(106, 300) == PAUSE_ACTION);
    assert(hit(106, 104) == 0 && hit(106, 225) == 0);
    assert(hit(106, 226) == -1 && hit(106, 233) == -1);
    assert(hit(106, 234) == 1 && hit(106, 355) == 1);
    assert(hit(106, 356) == -1 && hit(106, 363) == -1);
    assert(hit(106, 364) == 2 && hit(106, 485) == 2);
    assert(hit(0, 364) == IGNORE_ACTION && hit(211, 364) == IGNORE_ACTION);
    assert(hit(105, 486) == IGNORE_ACTION && hit(105, 491) == IGNORE_ACTION);
    assert(hit(0, 499) == IGNORE_ACTION && hit(211, 499) == IGNORE_ACTION);
    assert(hit(105, 500) == IGNORE_ACTION && hit(105, 519) == IGNORE_ACTION);
    assert(hit(105, 520) == -1);
    assert(tops[IGNORE_ACTION] + heights[IGNORE_ACTION] + bottom_padding == 520);
    assert(hit(0, 300) == 1 && hit(211, 300) == 1 && hit(212, 300) == -1);
    actions();
    expect_status(&ctx, "三个按钮已放大");
    unsigned writes_before = writes;
    /* Reading status and unrelated events cannot reapply a completed layout. */
    for (unsigned i = 0; i < 1000; ++i) {
        created(CONTENT, QUESTION);
    }
    assert(!queued && posts == 1 && writes == writes_before);
    build();
    last_label_created();
    dispatch();
    assert(layouts == 2);
    actions();

    build();
    sport = 7;
    unsigned before = heap_reads;
    last_label_created();
    assert(!queued && heap_reads == before);
    sport = 6;
    put(PARAM + 0x154, 7);
    last_label_created();
    assert(!queued);
    put(PARAM + 0x154, 0);
    last_label_created();
    dispatch();
    assert(layouts == 3);

    /* A stock countdown can also have six children. */
    build();
    kind = 0x3c;
    put(REM, 0xf003c);
    put(PARAM, 0x3c);
    put(SCREEN + 0x18, 0xf003c);
    writes_before = writes;
    last_label_created();
    kind = 0x3b;
    last_label_created();
    assert(!queued && writes == writes_before && hit(106, 300) == END_ACTION);
    assert(bottom_padding == 20);
    assert(title_opacity == 255 && title_top == 140 && title_height == 37);
    assert(word(CONTENT + 0x2c) == (CLICKABLE | SCROLLABLE | ELASTIC | MOMENTUM));

    /* Re-check the live popup and child identity at dispatch. */
    const uint32_t changed[] = {
        REM + 0x34, SCREEN, SCREEN + 4, VIEW + 0x74, TEXT, BUTTON, LABEL,
        BUTTON + 0x234, ATTR + 0x40 + 0x30
    };
    for (size_t i = 0; i < sizeof(changed) / sizeof(changed[0]); i++) {
        build();
        last_label_created();
        put(changed[i], 0);
        dispatch();
        assert(writes == writes_before);
    }
    build();
    last_label_created();
    object(LABEL + 0x300, 0x2ca3be08, BUTTON + 0x200);
    put(BUTTON + 0x234, LABEL + 0x300);
    dispatch();
    assert(writes == writes_before);
    build();
    last_label_created();
    slot = 0;
    dispatch();
    assert(writes == writes_before);
    build();
    last_label_created();
    sport = 7;
    dispatch();
    assert(writes == writes_before);

    build();
    post_error = -1;
    last_label_created();
    assert(!queued);
    expect_status(&ctx, "提交失败");
    post_error = 0;
    assert(writes == writes_before);
    last_label_created();
    assert(queued);
    assert(module->deactivate(&ctx) == 0 && !creation_event && !status_entry);
    assert(module->activate(&ctx) == 0);
    dispatch();
    assert(writes == writes_before);
    last_label_created();
    replace_slot_during_layout = true;
    dispatch();
    replace_slot_during_layout = false;
    assert(layouts == 4 && !queued);
    build();
    last_label_created();
    assert(module->deactivate(&ctx) == 0);
    dispatch();
    assert(!queued && layouts == 4 && !creation_event);
    assert(module->stop(&ctx) == 0);
    assert(module->activate(&ctx) == 0);
    fail_remove = true;
    assert(module->deactivate(&ctx) == CANOPUS_SVC_ERR_STATE && !status_entry);
    last_label_created();
    assert(!queued && layouts == 4);
    assert(module->activate(&ctx) == CANOPUS_SVC_ERR_STATE);
    fail_remove = false;
    assert(module->stop(&ctx) == 0 && !creation_event);
    puts("PASS: final label event, one UI job, pinned controls, drag recognition layout, native hit areas, reopen, filters and cleanup");
    return 0;
}
