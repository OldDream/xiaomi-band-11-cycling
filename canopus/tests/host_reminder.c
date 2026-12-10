#include "canopus_module_entry.h"
#include "../ride_end_reminder/host_adapter.h"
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
    BUTTON = BASE + 0xd00, LABEL = BASE + 0x1000
};
static unsigned char heap[0x1800];
static uint32_t slot = REM, sport = 6, root = ROOT;
static uint16_t kind = 0x3b;
static unsigned posts, writes, layouts, heap_reads;
static int lefts[3], widths[3], heights[3], tops[3];
static canopus_timer_callback_t timer;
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
    switch (address) {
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
    (void)object;
    (void)property;
    (void)value;
    (void)selector;
    ++writes;
}

void align(uint32_t object, uint32_t mode, int32_t x, int32_t y)
{
    assert(mode == 2 && x == 0);
    ++writes;
    if (object == QUESTION) {
        assert(y == 22);
    } else {
        int index = button_index(object);
        lefts[index] = 0;
        tops[index] = y;
    }
}

void set_size(uint32_t object, int32_t width, int32_t height)
{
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

void update_layout(uint32_t object)
{
    assert(object == CONTENT);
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
    object(SCREEN, 0x2ca3ba18, 0);
    put(SCREEN + 0x18, 0xf003b);
    children(SCREEN, ATTR, ARRAY, 1);
    put(ARRAY, CONTENT);
    object(CONTENT, 0x2ca3bbec, SCREEN);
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

static int32_t create(const struct canopus_context_v1 *context, uint32_t interval_ms,
                      int periodic, canopus_timer_callback_t callback, void *user_data)
{
    (void)context;
    assert(interval_ms == 30 && periodic && !user_data);
    timer = callback;
    return 7;
}

static int32_t handle(const struct canopus_context_v1 *context, int32_t timer_id)
{
    (void)context;
    assert(timer_id == 7);
    return 0;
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

static const struct canopus_time_obj time_service = {
    .timer_create = create,
    .timer_start = handle,
    .timer_destroy = handle
};
static const struct canopus_system_obj system_service = {
    .target_id = target,
    .is_safe_mode = safe
};
static const struct canopus_ui_obj ui_service = {
    .post = post
};
static const struct canopus_services_v1 services = {
    .struct_size = sizeof(services),
    .group_version = {
        [CANOPUS_SVC_SYSTEM] = 1,
        [CANOPUS_SVC_TIME] = 1
    }
};
static const struct canopus_context_v1 ctx = {
    .struct_size = sizeof(ctx),
    .services = &services,
    .system = &system_service,
    .time = &time_service,
    .ui = &ui_service
};

extern const struct canopus_module_descriptor_v1 *reminder_host_descriptor(void);

static void tick(void)
{
    unsigned reads_before = heap_reads;
    timer(&ctx, 7, NULL);
    assert(heap_reads == reads_before);
}

static void dispatch(void)
{
    assert(queued);
    canopus_ui_task_fn callback = queued;
    void *user_data = queued_data;
    queued = NULL;
    callback(&ctx, user_data);
}

static void cycles(unsigned count)
{
    while (count--) {
        tick();
        if (queued) {
            dispatch();
        }
    }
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
    assert(strcmp((const char *)module->module_version, "0.1.1") == 0);
    bad_firmware = true;
    assert(module->activate(&ctx) == CANOPUS_SVC_ERR_UNSUPPORTED);
    bad_firmware = false;
    build();
    assert(module->activate(&ctx) == 0);
    tick();
    assert(queued && posts == 1 && writes == 0);
    actions();
    assert(hit(106, 300) == END_ACTION);
    assert(hit(31, 300) == -1 && hit(180, 300) == -1);
    assert(hit(106, 340) == -1 && hit(106, 347) == -1);
    assert(hit(106, 348) == PAUSE_ACTION && hit(106, 428) == IGNORE_ACTION);
    for (int index = 0; index < 20; index++) {
        tick();
    }
    assert(posts == 1);
    dispatch();
    assert(layouts == 1);
    for (int i = 0; i < 3; i++) {
        assert(widths[i] == 212 && heights[i] == 122 && tops[i] == 104 + 130 * i);
    }

    /* At x = 106, y = 300 the first completed layout selects native pause (button 1). */
    assert(hit(106, 300) == PAUSE_ACTION);
    assert(hit(106, 104) == 0 && hit(106, 225) == 0);
    assert(hit(106, 226) == -1 && hit(106, 233) == -1);
    assert(hit(106, 234) == 1 && hit(106, 355) == 1);
    assert(hit(106, 356) == -1 && hit(106, 363) == -1);
    assert(hit(106, 364) == 2 && hit(106, 485) == 2);
    assert(hit(0, 300) == 1 && hit(211, 300) == 1 && hit(212, 300) == -1);
    actions();
    unsigned posts_before = posts;
    unsigned writes_before = writes;
    unsigned reads_before = heap_reads;
    cycles(1000);
    assert(posts - posts_before == 250 && writes == writes_before);
    assert(heap_reads - reads_before < 11000);
    slot = 0;
    tick();
    build();
    cycles(1);
    assert(layouts == 2);
    actions();
    /* Entirely unobserved close/reopen at identical addresses: bounded 4 ticks. */
    build();
    cycles(3);
    assert(layouts == 2);
    cycles(1);
    assert(layouts == 3);
    sport = 1;
    posts_before = posts;
    cycles(1000);
    assert(posts == posts_before);
    build();
    put(PARAM + 0x154, 1);
    writes_before = writes;
    cycles(1);
    assert(writes == writes_before);
    put(PARAM + 0x154, 0);
    cycles(1);
    assert(layouts == 4);
    /* Native countdown uses type/ID 0x3c, while retaining six children. */
    slot = 0;
    tick();
    build();
    kind = 0x3c;
    put(REM, 0x000f003c);
    put(PARAM, 0x3c);
    put(SCREEN + 0x18, 0x000f003c);
    assert(halfword(ATTR + 0x40 + 0x30) == 6);
    writes_before = writes;
    posts_before = posts;
    cycles(100);
    assert(writes == writes_before && posts == posts_before && hit(106, 300) == 0);
    /* Also reject a countdown identity if the rendered-type slot is stale. */
    kind = 0x3b;
    cycles(1);
    assert(writes == writes_before);
    /* A malformed child count is a separate structural guard. */
    slot = 0;
    tick();
    build();
    put(ATTR + 0x40 + 0x30, 2);
    cycles(1);
    assert(writes == writes_before);
    build();
    kind = 1;
    posts_before = posts;
    cycles(100);
    assert(posts == posts_before);
    kind = 0x3b;
    tick();
    assert(queued);
    sport = 1;
    writes_before = writes;
    dispatch();
    assert(writes == writes_before);
    build();
    tick();
    assert(queued);
    assert(module->deactivate(&ctx) == 0);
    dispatch();
    assert(writes == writes_before);
    /* A stale queued task must stay inert even after a fresh activation. */
    assert(module->activate(&ctx) == 0);
    tick();
    assert(queued);
    assert(module->deactivate(&ctx) == 0);
    assert(module->activate(&ctx) == 0);
    dispatch();
    assert(writes == writes_before);
    cycles(1);
    assert(layouts == 5);
    assert(module->deactivate(&ctx) == 0);
    /* Failed dispatch is retried, without leaving the pending flag latched. */
    build();
    assert(module->activate(&ctx) == 0);
    post_error = -1;
    tick();
    assert(!queued);
    post_error = 0;
    cycles(1);
    assert(layouts == 6);
    assert(module->deactivate(&ctx) == 0);
    /* Guards reject mismatched screen, renderer, sport view, text and controls. */
    build();
    assert(module->activate(&ctx) == 0);
    const uint32_t addresses[] = {
        REM + 0x34, SCREEN, VIEW + 0x74, TEXT, BUTTON, LABEL
    };
    for (unsigned i = 0; i < sizeof(addresses) / sizeof(addresses[0]); i++) {
        slot = 0;
        tick();
        build();
        put(addresses[i], 0);
        writes_before = writes;
        cycles(1);
        assert(writes == writes_before);
    }

    assert(module->deactivate(&ctx) == 0);
    /* Cache the identity validated by this task, even if native work changes
       the global slot while applying layout. The new slot needs an immediate task. */
    build();
    assert(module->activate(&ctx) == 0);
    replace_slot_during_layout = true;
    cycles(1);
    replace_slot_during_layout = false;
    tick();
    assert(queued != NULL);
    writes_before = writes;
    dispatch();
    assert(writes == writes_before);
    assert(module->deactivate(&ctx) == 0);
    puts("reminder host regression passed: first layout, native actions, bounded polling, reuse, branches, lifecycle");
}
