#ifndef RIDE_HOST_STATUS_H
#define RIDE_HOST_STATUS_H

#include "canopus_ui.h"
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static const struct canopus_ui_entry_v1 *status_entry;
static char status_text[512];

static int32_t set_entry(const struct canopus_context_v1 *ctx, const struct canopus_ui_entry_v1 *entry)
{
    (void)ctx;
    status_entry = entry;
    return 0;
}

static int32_t begin_tree(struct canopus_ui_context_v1 *ui, struct canopus_ui_tree_v1 **tree)
{
    (void)ui;
    status_text[0] = '\0';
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
    size_t used = strlen(status_text);
    int count = snprintf(status_text + used, sizeof(status_text) - used, "%s\n", props->text);
    assert(count >= 0 && (size_t)count < sizeof(status_text) - used);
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

static void expect_status(const struct canopus_context_v1 *ctx, const char *expected)
{
    assert(status_entry && status_entry->on_open(ctx, NULL, NULL) == 0);
    assert(strstr(status_text, expected) != NULL);
}

#endif
