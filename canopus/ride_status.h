#ifndef RIDE_STATUS_H
#define RIDE_STATUS_H

#include "canopus_ui.h"

/* Only opening the manager entry builds this page. It never refreshes itself. */
static inline void ride_status_register(const struct canopus_context_v1 *ctx,
                                        const struct canopus_ui_entry_v1 *entry)
{
    if (ctx->struct_size < offsetof(struct canopus_context_v1, ui) + sizeof(ctx->ui) ||
        ctx->ui == NULL || ctx->ui->set_entry == NULL) {
        return;
    }
    if (entry == NULL || (ctx->ui->tree_begin && ctx->ui->tree_commit && ctx->ui->tree_abort &&
                          ctx->ui->navigation_page && ctx->ui->text && ctx->ui->end)) {
        (void)ctx->ui->set_entry(ctx, entry);
    }
}

static inline uint32_t ride_text_length(const char *text)
{
    uint32_t size = 0;
    while (text[size] != '\0') ++size;
    return size;
}

static inline int32_t ride_status_page(const struct canopus_context_v1 *ctx,
                                       struct canopus_ui_context_v1 *ui,
                                       const char *title, const char *message)
{
    const struct canopus_ui_navigation_page_props_v1 page = {
        .struct_size = sizeof(page), .title = title, .title_len = ride_text_length(title)
    };
    const struct canopus_ui_text_props_v1 status = {
        .struct_size = sizeof(status), .text = message, .text_len = ride_text_length(message),
        .style = CANOPUS_UI_TEXT_BODY
    };
    struct canopus_ui_tree_v1 *tree;
    int32_t rc = ctx->ui->tree_begin(ui, &tree);
    if (rc != CANOPUS_UI_OK) return rc;
    rc = ctx->ui->navigation_page(tree, 1, &page);
    if (rc == CANOPUS_UI_OK) rc = ctx->ui->text(tree, 2, &status);
    if (rc == CANOPUS_UI_OK) rc = ctx->ui->end(tree);
    if (rc == CANOPUS_UI_OK) return ctx->ui->tree_commit(tree);
    ctx->ui->tree_abort(tree);
    return rc;
}

#endif
