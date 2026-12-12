#include "canopus_module_entry.h"
#include "../ride_status.h"
#include <stdbool.h>

#define TARGET_ID "xiaomi-band-11-4.100.179"

enum {
    REMINDER_LAYER_SLOT = 0x200d2478,
    REMINDER_LAYER_CLASS = 0x2ca3b9f4,
    EVENT_CHILD_CREATED = 0x26,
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
    FLAG_SCROLL_ELASTIC = 1u << 5,
    FLAG_SCROLL_MOMENTUM = 1u << 6,
    FLAG_FLOATING = 1u << 18,
    PART_MAIN = 0,
    STATE_PRESSED = 0x20,
    STYLE_WIDTH = 1,
    STYLE_RADIUS = 12,
    STYLE_PAD_BOTTOM = 17,
    STYLE_TEXT_COLOR = 88,
    STYLE_TEXT_FONT = 90,
    STYLE_OPA = 95,
    SCREEN_WIDTH = 212,
    QUESTION_WIDTH = 144,
    QUESTION_TOP = 22,
    FIRST_BUTTON_TOP = 104,
    BUTTON_HEIGHT = 122,
    BUTTON_GAP = 8,
    SCREEN_HEIGHT = 520,
    IGNORE_BUTTON_HEIGHT = SCREEN_HEIGHT - FIRST_BUTTON_TOP - 2 * (BUTTON_HEIGHT + BUTTON_GAP)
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
typedef void (*event_cb)(void *event);
typedef void *(*add_event_fn)(uint32_t object, event_cb cb, uint32_t code, void *data);
typedef int (*remove_event_fn)(uint32_t object, event_cb cb);
typedef void (*background_fn)(uint32_t object, uint32_t rgb);

#ifndef RIDE_REMINDER_HOST
static const add_event_fn add_event = (add_event_fn)0x0c37fbedu;
static const remove_event_fn remove_event = (remove_event_fn)0x0c37fc33u;
static const set_style_fn set_style = (set_style_fn)0x0c383435u;
static const align_fn align = (align_fn)0x0c38361du;
static const size_fn set_size = (size_fn)0x0c3836d3u;
static const flags_fn add_flags = (flags_fn)0x0c38221bu;
static const flags_fn clear_flags = (flags_fn)0x0c3822a7u;
static const layout_fn update_layout = (layout_fn)0x0c383f01u;
static const font_fn resolve_font = (font_fn)0x0c509355u;
static const background_fn set_button_background = (background_fn)0x0c694577u;

#else
#include "host_adapter.h"
#endif

/* The .179 UI owner serializes activation, native events and posted jobs. */
static const struct canopus_context_v1 *context;
static uint32_t registered_layer;
static uint32_t pending_label;
static uintptr_t generation;
static const char *last_status;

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
    if (!is_child(parent, registered_layer, REMINDER_SCREEN_CLASS) ||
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

static void pin_reminder(uint32_t content, uint32_t title, uint32_t question,
                         const uint32_t buttons[3])
{
    /* The full-height Ignore button uses the stock 20 px bottom inset. */
    set_style(content, STYLE_PAD_BOTTOM, 0, PART_MAIN);
    clear_flags(content, FLAG_SCROLL_ELASTIC | FLAG_SCROLL_MOMENTUM);
    add_flags(question, FLAG_FLOATING);
    for (size_t i = 0; i < 3; i++) {
        add_flags(buttons[i], FLAG_FLOATING);
    }

    /* With zero scroll range .179 can count a drag within a button as a tap.
     * Keep one transparent row for the native gesture recognizer using the
     * redundant title. HIDDEN would exclude it from the scroll bounds.
     * Only this row can move. No touch callbacks or timers are needed. */
    set_style(title, STYLE_OPA, 0, PART_MAIN);
    set_size(title, SCREEN_WIDTH, 1);
    align(title, ALIGN_TOP_MID, 0, SCREEN_HEIGHT);
}

static bool layout_reminder(uint32_t reminder, uint32_t expected_label)
{
    static const uint32_t backgrounds[] = {0x252525, 0x3d5263, 0xc5ef88};
    static const uint32_t foregrounds[] = {0xffe61b, 0xf5f7fa, 0x17220d};
    uint32_t content = cycling_reminder(reminder);
    if (content == 0) {
        return false;
    }
    uint32_t children = child_array(content, 6);
    if (children == 0) {
        return false;
    }

    uint32_t image = word(children);
    uint32_t title = word(children + 4);
    uint32_t question = word(children + 8);
    if (!is_child(image, content, IMAGE_CLASS) ||
        !is_child(title, content, LABEL_CLASS) ||
        !is_child(question, content, LABEL_CLASS)) {
        return false;
    }
    if ((word(image + 0x2c) & FLAG_HIDDEN) != 0) {
        return false;
    }
    uint32_t text = word(question + 0x34);
    /* The fixed two-line layout is sized for the stock Simplified Chinese copy. */
    if (!in_heap(text, sizeof(question_text)) ||
        !same_bytes((const volatile char *)(uintptr_t)text, question_text, sizeof(question_text))) {
        return false;
    }

    uint32_t buttons[3];
    uint32_t labels[3];
    for (size_t i = 0; i < 3; i++) {
        buttons[i] = word(children + 4u * (3u + i));
        if (!is_child(buttons[i], content, BUTTON_CLASS)) {
            return false;
        }
        labels[i] = word(buttons[i] + 0x34);
        if (!is_child(labels[i], buttons[i], BUTTON_LABEL_CLASS)) {
            return false;
        }
    }

    if (labels[2] != expected_label) {
        return false;
    }

    /* These are the firmware's own 26 px and 32 px fonts. */
    uint32_t question_font = resolve_font(QUESTION_FONT_STYLE);
    uint32_t button_font = resolve_font(ACTION_FONT_STYLE);
    if (!heap_object(question_font, 0x20) || !heap_object(button_font, 0x20)) {
        return false;
    }

    set_style(question, STYLE_WIDTH, QUESTION_WIDTH, PART_MAIN);
    set_style(question, STYLE_TEXT_FONT, question_font, PART_MAIN);
    set_style(question, STYLE_TEXT_COLOR, 0xffffff, PART_MAIN);
    align(question, ALIGN_TOP_MID, 0, QUESTION_TOP);

    /* Keep the top corners square. Only the q66 panel rounds the bottom
     * of Ignore, which extends to the last row of the display. */
    for (size_t i = 0; i < 3; i++) {
        set_size(buttons[i], SCREEN_WIDTH, i == 2 ? IGNORE_BUTTON_HEIGHT : BUTTON_HEIGHT);
        align(buttons[i], ALIGN_TOP_MID, 0, FIRST_BUTTON_TOP + (BUTTON_HEIGHT + BUTTON_GAP) * (int32_t)i);
        set_style(buttons[i], STYLE_RADIUS, 0, PART_MAIN);
        set_style(buttons[i], STYLE_RADIUS, 0, STATE_PRESSED);
        set_button_background(buttons[i], backgrounds[i]);
        set_style(labels[i], STYLE_TEXT_FONT, button_font, PART_MAIN);
        set_style(labels[i], STYLE_TEXT_COLOR, foregrounds[i], PART_MAIN);
    }
    pin_reminder(content, title, question, buttons);
    add_flags(image, FLAG_HIDDEN);
    update_layout(content);
    return true;
}

static bool eligible(void)
{
    /* Reject other reminder kinds before reading the layer and sport. */
    return halfword(RENDERED_REMINDER_KIND) == REMINDER_KIND &&
           word(REMINDER_LAYER_SLOT) == registered_layer &&
           word(SPORTS_VIEW_KIND) == OUTDOOR_CYCLING;
}

static void finish_creation(const struct canopus_context_v1 *ctx, void *data)
{
    if (context != ctx || (uintptr_t)data != generation || pending_label == 0) return;
    uint32_t expected = pending_label;
    pending_label = 0;
    /* Reacquire the live tree. The saved identity is never dereferenced. */
    if (eligible() && layout_reminder(word(ACTIVE_REMINDER_SLOT), expected)) {
        last_status = "按钮创建已触发，三个按钮已放大。";
    } else {
        last_status = "收到创建事件，提醒已关闭或布局不匹配。";
    }
}

static void on_child_created(void *event)
{
    /* On .179 CHILD_CREATED bubbles to the popup layer. Word 0 is the
     * current target, 1 the original parent, 4 the newly created child. */
    const uint32_t *fields = event;
    if (context == NULL || fields[0] != registered_layer || !eligible()) return;
    uint32_t button = fields[1];
    uint32_t label = fields[4];
    if (!is_child(label, button, BUTTON_LABEL_CLASS)) return;
    uint32_t content = cycling_reminder(word(ACTIVE_REMINDER_SLOT));
    if (!content || !is_child(button, content, BUTTON_CLASS)) return;
    uint32_t children = child_array(content, 6);
    if (!children || word(children + 20) != button) return;

    /* The native constructor fills the label pointer and styles after its
     * creation event. Finish once on the UI owner after that call returns. */
    bool already_queued = pending_label != 0;
    pending_label = label;
    if (already_queued) return;
    last_status = "收到按钮创建事件，等待原厂完成布局。";
    if (context->ui->post(context, finish_creation, (void *)generation) != 0) {
        pending_label = 0;
        last_status = "收到按钮创建事件，界面任务提交失败。";
    }
}

static int32_t open_status(const struct canopus_context_v1 *ctx,
                           struct canopus_ui_context_v1 *ui, void *data)
{
    (void)data;
    return ride_status_page(ctx, ui, "结束提醒", last_status);
}

static const struct canopus_ui_entry_v1 status_entry = {
    .struct_size = sizeof(status_entry),
    .label = "结束提醒状态",
    .on_open = open_status
};

static int32_t prepare(const struct canopus_context_v1 *ctx)
{
    if (!canopus_services_has(ctx, CANOPUS_SVC_SYSTEM, 1) ||
        ctx->struct_size < offsetof(struct canopus_context_v1, ui) + sizeof(ctx->ui) ||
        ctx->system == NULL || ctx->system->target_id == NULL || ctx->system->is_safe_mode == NULL ||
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
    if (registered_layer == 0) return 0;
    if (context != NULL) {
        context = NULL;
        pending_label = 0;
        ride_status_register(ctx, NULL);
    }
    /* Keep the registration for a cleanup retry if the owner is still live. */
    uint32_t layer = word(REMINDER_LAYER_SLOT);
    if (layer == registered_layer && word(layer) == REMINDER_LAYER_CLASS &&
        !remove_event(layer, on_child_created)) {
        return CANOPUS_SVC_ERR_STATE;
    }
    registered_layer = 0;
    return 0;
}

static int32_t activate(const struct canopus_context_v1 *ctx)
{
    if (registered_layer != 0) return CANOPUS_SVC_ERR_STATE;
    int32_t result = prepare(ctx);
    if (result != 0) return result;
    uint32_t layer = word(REMINDER_LAYER_SLOT);
    if (!heap_object(layer, 0x38) || word(layer) != REMINDER_LAYER_CLASS) {
        return CANOPUS_SVC_ERR_UNSUPPORTED;
    }
    if (!add_event(layer, on_child_created, EVENT_CHILD_CREATED, NULL)) {
        return CANOPUS_SVC_ERR_NOMEM;
    }
    ++generation;
    registered_layer = layer;
    context = ctx;
    last_status = "等待户外骑行的三按钮提醒。";
    ride_status_register(ctx, &status_entry);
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
    .module_version = "0.1.7",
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
