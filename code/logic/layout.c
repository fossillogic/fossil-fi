/**
 * -----------------------------------------------------------------------------
 * Project: Fossil Logic — Fossil Fi
 * layout.c — simple box / stack / grid layout
 * Licensed under Apache-2.0. Copyright (C) 2013-Current Fossil Logic.
 * -----------------------------------------------------------------------------
 */
#include "fossil/fi/layout.h"
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static int layout_clamp_coordinate(int64_t value)
{
    if (value > INT_MAX) return INT_MAX;
    if (value < INT_MIN) return INT_MIN;
    return (int)value;
}

int32_t fossil_fi_layout_create(fossil_fi_layout_t *layout,
                                fossil_fi_layout_kind_t kind,
                                int x, int y, int width, int height)
{
    if (!layout || (size_t)8 > SIZE_MAX / sizeof(fossil_fi_widget_t *)) return -1;
    memset(layout, 0, sizeof(*layout));
    layout->kind = kind;
    layout->x = x;
    layout->y = y;
    layout->width = width;
    layout->height = height;
    layout->gap = 1;
    layout->columns = 1;
    layout->flex_grow = 1;
    layout->flex_shrink = 1;
    layout->child_capacity = 8;
    layout->children = (fossil_fi_widget_t **)calloc(
        (size_t)layout->child_capacity, sizeof(fossil_fi_widget_t *));
    if (!layout->children) {
        memset(layout, 0, sizeof(*layout));
        return -1;
    }
    return 0;
}

void fossil_fi_layout_destroy(fossil_fi_layout_t *layout)
{
    if (!layout) return;
    free(layout->children);
    memset(layout, 0, sizeof(*layout));
}

int32_t fossil_fi_layout_add(fossil_fi_layout_t *layout, fossil_fi_widget_t *child)
{
    if (!layout || !child || layout->child_count < 0 ||
        layout->child_capacity < 0 || layout->child_count > layout->child_capacity ||
        (layout->child_capacity > 0 && !layout->children)) return -1;
    if (layout->child_count >= layout->child_capacity) {
        int ncap;
        if (layout->child_capacity == 0) {
            ncap = 8;
        } else {
            if (layout->child_capacity > INT_MAX / 2) return -1;
            ncap = layout->child_capacity * 2;
        }
        if ((size_t)ncap > SIZE_MAX / sizeof(fossil_fi_widget_t *)) return -1;
        fossil_fi_widget_t **n = (fossil_fi_widget_t **)realloc(
            layout->children, (size_t)ncap * sizeof(fossil_fi_widget_t *));
        if (!n) return -1;
        layout->children = n;
        layout->child_capacity = ncap;
    }
    layout->children[layout->child_count++] = child;
    return 0;
}

void fossil_fi_layout_reflow(fossil_fi_layout_t *layout)
{
    if (!layout || !layout->children || layout->child_count <= 0 ||
        layout->child_capacity <= 0) return;

    int count = layout->child_count < layout->child_capacity
        ? layout->child_count : layout->child_capacity;

    if (layout->kind == FOSSIL_FI_LAYOUT_VERTICAL ||
        layout->kind == FOSSIL_FI_LAYOUT_COLUMN) {
        int visible = 0;
        int64_t total = 0;
        for (int i = 0; i < count; ++i) {
            if (layout->children[i]) {
                ++visible;
                total += layout->children[i]->height > 0
                    ? layout->children[i]->height : 0;
            }
        }

        int gap = layout->gap > 0 ? layout->gap : 0;
        int64_t available = (int64_t)layout->height;
        int64_t gaps = (int64_t)(visible > 0 ? visible - 1 : 0) * gap;
        int grow_count = 0;
        for (int i = 0; i < count; ++i) {
            if (layout->children[i] && layout->children[i]->height == 0)
                ++grow_count;
        }

        int64_t extra = available - total - gaps;
        int64_t cy = layout->y;
        int64_t grow_share = grow_count > 0 && extra > 0 ? extra / grow_count : 0;

        for (int i = 0; i < count; ++i) {
            fossil_fi_widget_t *w = layout->children[i];
            if (!w) continue;

            if (grow_count > 0 && w->height == 0)
                w->height = (int)grow_share;
            else if (extra < 0 && total > 0 && w->height > 0) {
                int64_t reduced = (int64_t)w->height + extra * w->height / total;
                w->height = reduced > 0 ? (int)reduced : 0;
            }

            w->x = layout_clamp_coordinate(
                (int64_t)layout->x + ((int64_t)layout->width - w->width) / 2);
            w->y = layout_clamp_coordinate(cy);
            cy += (int64_t)w->height + gap;
        }
    } else if (layout->kind == FOSSIL_FI_LAYOUT_HORIZONTAL ||
               layout->kind == FOSSIL_FI_LAYOUT_ROW ||
               layout->kind == FOSSIL_FI_LAYOUT_FLEX) {
        int visible = 0;
        int64_t total = 0;
        for (int i = 0; i < count; ++i) {
            if (layout->children[i]) {
                ++visible;
                total += layout->children[i]->width > 0
                    ? layout->children[i]->width : 0;
            }
        }

        int gap = layout->gap > 0 ? layout->gap : 0;
        int64_t available = (int64_t)layout->width;
        int64_t gaps = (int64_t)(visible > 0 ? visible - 1 : 0) * gap;
        int grow_count = 0;
        for (int i = 0; i < count; ++i) {
            if (layout->children[i] && layout->children[i]->width == 0)
                ++grow_count;
        }

        int64_t extra = available - total - gaps;
        int64_t cx = layout->x;
        int64_t grow_share = grow_count > 0 && extra > 0 &&
            (layout->kind != FOSSIL_FI_LAYOUT_FLEX || layout->flex_grow > 0)
            ? extra / grow_count : 0;

        for (int i = 0; i < count; ++i) {
            fossil_fi_widget_t *w = layout->children[i];
            if (!w) continue;

            if (grow_count > 0 && w->width == 0 &&
                (layout->kind != FOSSIL_FI_LAYOUT_FLEX || layout->flex_grow > 0))
                w->width = (int)grow_share;
            else if (extra < 0 && total > 0 && w->width > 0 &&
                     (layout->kind != FOSSIL_FI_LAYOUT_FLEX || layout->flex_shrink > 0)) {
                int64_t reduced = (int64_t)w->width + extra * w->width / total;
                w->width = reduced > 0 ? (int)reduced : 0;
            }

            w->x = layout_clamp_coordinate(cx);
            w->y = layout_clamp_coordinate(
                (int64_t)layout->y + ((int64_t)layout->height - w->height) / 2);
            cx += (int64_t)w->width + gap;
        }
    } else if (layout->kind == FOSSIL_FI_LAYOUT_GRID) {
        int columns = layout->columns > 0 ? layout->columns : 1;
        int gap = layout->gap > 0 ? layout->gap : 0;
        int64_t available = (int64_t)layout->width
            - (int64_t)(columns - 1) * gap;
        int cell_w = available > 0
            ? (int)(available / columns)
            : 0;
        int col = 0;
        int64_t row_y = layout->y;
        int64_t row_height = 0;

        for (int i = 0; i < count; ++i) {
            fossil_fi_widget_t *w = layout->children[i];
            if (!w) continue;

            int64_t cell_x = (int64_t)layout->x
                + (int64_t)col * ((int64_t)cell_w + gap);
            w->x = layout_clamp_coordinate(
                cell_x + ((int64_t)cell_w - w->width) / 2);
            w->y = layout_clamp_coordinate(row_y);

            if (w->height > row_height) row_height = w->height;
            col++;
            if (col >= columns) {
                col = 0;
                row_y += row_height + gap;
                row_height = 0;
            }
        }
    }
}

void fossil_fi_layout_draw(fossil_fi_layout_t *layout, fossil_fi_screen_t *screen)
{
    if (!layout || !screen || !layout->children || layout->child_count <= 0 ||
        layout->child_capacity <= 0) return;
    int count = layout->child_count < layout->child_capacity
        ? layout->child_count : layout->child_capacity;
    for (int i = 0; i < count; ++i) {
        if (layout->children[i])
            fossil_fi_widget_draw(layout->children[i], screen);
    }
}
