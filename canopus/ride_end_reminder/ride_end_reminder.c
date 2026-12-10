#include "canopus_module_entry.h"
#include <stdbool.h>

#define TARGET_ID "xiaomi-band-11-4.100.179"

enum {
    ACTIVE_REMINDER_SLOT = 0x20096038,
    RENDERED_REMINDER_KIND = 0x2008d604,
    REMINDER_ID = 0x000f003b,
    REMINDER_KIND = 0x3b,
    REMINDER_RENDERER = 0x0c5cb3f1,
    REMINDER_SCREEN_CLASS = 0x2ca3ba18,
    REMINDER_CONTENT_CLASS = 0x2ca3bbec,
    IMAGE_CLASS = 0x2ca12e7c,
    LABEL_CLASS = 0x2ca159b4,
    BUTTON_CLASS = 0x2ca3be2c,
    BUTTON_LABEL_CLASS = 0x2ca3be08,
    SPORTS_VIEW_ROOT = 0x200c8ac8,
    SPORTS_VIEW_KIND = 0x200c94e8,
    RIDE_VIEW_STATE = 0x2008cca0,
    OUTDOOR_CYCLING = 6,
    FIRMWARE_BUILD_ADDRESS = 0x0ca0a836,
    QUESTION_FONT_STYLE = 0x200c46f0,
    ACTION_FONT_STYLE = 0x200c4730,
    ALIGN_TOP_MID = 2,
    FLAG_HIDDEN = 1,
    PART_MAIN = 0,
    STATE_PRESSED = 0x20,
    STYLE_WIDTH = 1,
    STYLE_RADIUS = 12,
    STYLE_TEXT_COLOR = 88,
    STYLE_TEXT_FONT = 90,
    SCREEN_WIDTH = 212,
    QUESTION_WIDTH = 144,
    QUESTION_TOP = 22,
    FIRST_BUTTON_TOP = 104,
    BUTTON_HEIGHT = 122,
    BUTTON_GAP = 8,
    POLL_INTERVAL_MS = 30,
    COMPLETED_RECHECK_TICKS = 4
};

static const char target[] = TARGET_ID;
static const char firmware_build[] = "user-4.100.179-cn-202609302100\n";
static const char question_text[] = "您已经结束运动了吗？";

typedef void (*set_style_fn)(uint32_t object, uint32_t property,
                             uint32_t value, uint32_t selector);
typedef void (*align_fn)(uint32_t object, uint32_t align, int32_t x, int32_t y);
typedef void (*size_fn)(uint32_t object, int32_t width, int32_t height);
typedef void (*flags_fn)(uint32_t object, uint32_t flags);
typedef void (*layout_fn)(uint32_t object);
typedef uint32_t (*font_fn)(uint32_t native_style);
typedef void (*background_fn)(uint32_t object, uint32_t rgb);

#ifndef RIDE_REMINDER_HOST
static const set_style_fn set_style = (set_style_fn)0x0c383435u;
static const align_fn align = (align_fn)0x0c38361du;
static const size_fn set_size = (size_fn)0x0c3836d3u;
static const flags_fn add_flags = (flags_fn)0x0c38221bu;
static const layout_fn update_layout = (layout_fn)0x0c383f01u;
static const font_fn resolve_font = (font_fn)0x0c509355u;
static const background_fn set_button_background = (background_fn)0x0c694577u;

#else
#include "host_adapter.h"
#endif

static volatile int32_t timer_id = -1;
static volatile bool active;

static uint32_t cached_reminder;
static unsigned quiet_ticks;
static bool pending;
static uintptr_t generation;

#ifndef RIDE_REMINDER_HOST
static uint32_t word(uint32_t address)
{
    return *(const volatile uint32_t *)(uintptr_t)address;
}

static uint16_t halfword(uint32_t address)
{
    return *(const volatile uint16_t *)(uintptr_t)address;
}

#endif

static bool in_heap(uint32_t address, uint32_t size)
{
    return address >= 0x3c000000u && address <= 0x3d000000u - size;
}

static bool heap_object(uint32_t address, uint32_t size)
{
    return (address & 3u) == 0 && in_heap(address, size);
}

static bool same_bytes(const volatile char *observed, const char *expected, size_t n)
{
    if (observed == NULL) {
        return false;
    }
    for (size_t i = 0; i < n; i++) {
#ifdef RIDE_REMINDER_HOST
        char byte = reminder_host_byte((uintptr_t)observed + i);
#else
        char byte = observed[i];
#endif
        if (byte != expected[i]) {
            return false;
        }
    }
    return true;
}

static bool is_child(uint32_t object, uint32_t parent, uint32_t class)
{
    return heap_object(object, 0x38) &&
           word(object) == class && word(object + 4) == parent;
}

static uint32_t child_array(uint32_t object, uint16_t expected_count)
{
    uint32_t attributes = word(object + 8);
    if (!heap_object(attributes, 0x32) || halfword(attributes + 0x30) != expected_count) {
        return 0;
    }
    uint32_t children = word(attributes);
    return heap_object(children, 4u * expected_count) ? children : 0;
}

static uint32_t cycling_reminder(uint32_t reminder)
{
    uint32_t root = word(SPORTS_VIEW_ROOT);
    if (word(SPORTS_VIEW_KIND) != OUTDOOR_CYCLING || !heap_object(root, 4)) {
        return 0;
    }
    uint32_t view = word(root);
    if (!heap_object(view, 0x78) || word(view + 0x74) != RIDE_VIEW_STATE) {
        return 0;
    }

    if (!heap_object(reminder, 0x38) || word(reminder) != REMINDER_ID ||
        word(reminder + 0x34) != REMINDER_RENDERER) {
        return 0;
    }
    uint32_t parameters = word(reminder + 8);
    if (!heap_object(parameters, 0x156) || halfword(parameters) != REMINDER_KIND) {
        return 0;
    }
    uint16_t mode = halfword(parameters + 0x154);
    /* Zero means the renderer uses the current sport, checked above. */
    if (mode != 0 && mode != OUTDOOR_CYCLING) {
        return 0;
    }

    uint32_t parent = word(reminder + 4);
    if (!heap_object(parent, 0x34) || word(parent) != REMINDER_SCREEN_CLASS ||
        word(parent + 0x18) != REMINDER_ID) {
        return 0;
    }
    uint32_t children = child_array(parent, 1);
    if (children == 0) {
        return 0;
    }
    uint32_t content = word(children);
    return is_child(content, parent, REMINDER_CONTENT_CLASS) ? content : 0;
}

static void layout_reminder(uint32_t reminder)
{
    static const uint32_t backgrounds[] = {0x252525, 0x3d5263, 0xc5ef88};
    static const uint32_t foregrounds[] = {0xffe61b, 0xf5f7fa, 0x17220d};
    uint32_t content = cycling_reminder(reminder);
    if (content == 0) {
        return;
    }
    uint32_t children = child_array(content, 6);
    if (children == 0) {
        return;
    }

    uint32_t image = word(children);
    uint32_t title = word(children + 4);
    uint32_t question = word(children + 8);
    if (!is_child(image, content, IMAGE_CLASS) ||
        !is_child(title, content, LABEL_CLASS) ||
        !is_child(question, content, LABEL_CLASS)) {
        return;
    }
    if ((word(image + 0x2c) & FLAG_HIDDEN) != 0) {
        cached_reminder = reminder;
        quiet_ticks = 0;
        return;
    }
    uint32_t text = word(question + 0x34);
    /* The fixed two-line layout is sized for the stock Simplified Chinese copy. */
    if (!in_heap(text, sizeof(question_text)) ||
        !same_bytes((const volatile char *)(uintptr_t)text, question_text, sizeof(question_text))) {
        return;
    }

    uint32_t buttons[3];
    uint32_t labels[3];
    for (size_t i = 0; i < 3; i++) {
        buttons[i] = word(children + 4u * (3u + i));
        if (!is_child(buttons[i], content, BUTTON_CLASS)) {
            return;
        }
        labels[i] = word(buttons[i] + 0x34);
        if (!is_child(labels[i], buttons[i], BUTTON_LABEL_CLASS)) {
            return;
        }
    }

    /* These are the firmware's own 26 px and 32 px fonts. */
    uint32_t question_font = resolve_font(QUESTION_FONT_STYLE);
    uint32_t button_font = resolve_font(ACTION_FONT_STYLE);
    if (!heap_object(question_font, 0x20) || !heap_object(button_font, 0x20)) {
        return;
    }

    set_style(question, STYLE_WIDTH, QUESTION_WIDTH, PART_MAIN);
    set_style(question, STYLE_TEXT_FONT, question_font, PART_MAIN);
    set_style(question, STYLE_TEXT_COLOR, 0xffffff, PART_MAIN);
    align(question, ALIGN_TOP_MID, 0, QUESTION_TOP);

    for (size_t i = 0; i < 3; i++) {
        set_size(buttons[i], SCREEN_WIDTH, BUTTON_HEIGHT);
        align(buttons[i], ALIGN_TOP_MID, 0, FIRST_BUTTON_TOP + (BUTTON_HEIGHT + BUTTON_GAP) * (int32_t)i);
        set_style(buttons[i], STYLE_RADIUS, 0, PART_MAIN);
        set_style(buttons[i], STYLE_RADIUS, 0, STATE_PRESSED);
        set_button_background(buttons[i], backgrounds[i]);
        set_style(labels[i], STYLE_TEXT_FONT, button_font, PART_MAIN);
        set_style(labels[i], STYLE_TEXT_COLOR, foregrounds[i], PART_MAIN);
    }
    add_flags(title, FLAG_HIDDEN);
    add_flags(image, FLAG_HIDDEN);
    update_layout(content);
    cached_reminder = reminder;
    quiet_ticks = 0;
}

static bool eligible(void)
{
    return halfword(RENDERED_REMINDER_KIND) == REMINDER_KIND &&
           word(SPORTS_VIEW_KIND) == OUTDOOR_CYCLING &&
           heap_object(word(SPORTS_VIEW_ROOT), 4) &&
           heap_object(word(ACTIVE_REMINDER_SLOT), 0x38);
}

static void refresh_on_ui(const struct canopus_context_v1 *ctx, void *data)
{
    (void)ctx;
    if ((uintptr_t)data != generation) {
        return;
    }
    pending = false;
    if (active && eligible()) {
        cached_reminder = 0;
        uint32_t reminder = word(ACTIVE_REMINDER_SLOT);
        layout_reminder(reminder);
    }
}

static void refresh(const struct canopus_context_v1 *ctx, int32_t id, void *data)
{
    (void)data;
    if (!active || id != timer_id) {
        return;
    }
    if (!eligible()) {
        cached_reminder = 0;
        quiet_ticks = 0;
        return;
    }
    /* Cached addresses are identities only: never dereference old UI objects.
       Reacquire the live tree on the UI thread at most every 120 ms once done. */
    if (cached_reminder == word(ACTIVE_REMINDER_SLOT) && ++quiet_ticks < COMPLETED_RECHECK_TICKS) {
        return;
    }
    if (!pending) {
        pending = true;
        if (ctx->ui->post(ctx, refresh_on_ui, (void *)generation) != 0) {
            pending = false;
        }
    }
}

static int32_t prepare(const struct canopus_context_v1 *ctx)
{
    if (!canopus_services_has(ctx, CANOPUS_SVC_SYSTEM, 1) ||
        !canopus_services_has(ctx, CANOPUS_SVC_TIME, 1) ||
        ctx->struct_size < offsetof(struct canopus_context_v1, ui) + sizeof(ctx->ui) ||
        ctx->ui == NULL || ctx->ui->post == NULL ||
        ctx->system->is_safe_mode(ctx) ||
        !same_bytes(ctx->system->target_id(ctx), target, sizeof(target)) ||
        !same_bytes((const volatile char *)(uintptr_t)FIRMWARE_BUILD_ADDRESS,
                    firmware_build, sizeof(firmware_build))) {
        return CANOPUS_SVC_ERR_UNSUPPORTED;
    }
    return 0;
}

static int32_t deactivate(const struct canopus_context_v1 *ctx)
{
    active = false;
    ++generation;
    pending = false;
    cached_reminder = 0;
    quiet_ticks = 0;
    if (timer_id < 0) {
        return 0;
    }
    int32_t result = ctx->time->timer_destroy(ctx, timer_id);
    if (result == 0) {
        timer_id = -1;
    }
    return result;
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
    timer_id = ctx->time->timer_create(ctx, POLL_INTERVAL_MS, 1, refresh, NULL);
    if (timer_id < 0) {
        return timer_id;
    }
    result = ctx->time->timer_start(ctx, timer_id);
    if (result != 0) {
        (void)deactivate(ctx);
        return result;
    }
    ++generation;
    active = true;
    return 0;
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
    .module_id = "ride_end_prompt",
    .module_version = "0.1.1",
    .build_id = "ride-end-reminder-179",
    .target_id = TARGET_ID,
    .prepare = prepare,
    .activate = activate,
    .deactivate = deactivate,
    .stop = deactivate,
    .query = query
};

#ifdef RIDE_REMINDER_HOST
const struct canopus_module_descriptor_v1 *reminder_host_descriptor(void) { return &descriptor; }
#else
CANOPUS_MODULE_ENTRY(descriptor)
#endif
