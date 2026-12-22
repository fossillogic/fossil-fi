/**
 * -----------------------------------------------------------------------------
 * Project: Fossil Logic — Fossil Fi (Friendly Interface)
 *
 * Simple layout helpers (box, horizontal/vertical stack, grid).
 *
 * Licensed under the Apache License, Version 2.0.
 * Author: Michael Gene Brockus (Dreamer)
 * Copyright (C) 2013-Current Fossil Logic. All rights reserved.
 * -----------------------------------------------------------------------------
 */
#ifndef FOSSIL_FI_LAYOUT_H
#define FOSSIL_FI_LAYOUT_H

#include "widget.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    /** Arrange children from left to right, centering them vertically. */
    FOSSIL_FI_LAYOUT_HORIZONTAL = 0,
    /** Arrange children from top to bottom, centering them horizontally. */
    FOSSIL_FI_LAYOUT_VERTICAL,
    /** Arrange children in rows using the configured number of columns. */
    FOSSIL_FI_LAYOUT_GRID,
    /** Distribute a row using each child's grow and shrink factors. */
    FOSSIL_FI_LAYOUT_FLEX,
    /** Explicit row layout manager. */
    FOSSIL_FI_LAYOUT_ROW,
    /** Explicit column layout manager. */
    FOSSIL_FI_LAYOUT_COLUMN,
    /** Position children using explicit coordinates. */
    FOSSIL_FI_LAYOUT_ABSOLUTE,
    /** Position children relative to layout edges or corners. */
    FOSSIL_FI_LAYOUT_ANCHOR
} fossil_fi_layout_kind_t;

/** Edges and corners supported by anchor layouts. */

typedef enum {
    FOSSIL_FI_LAYOUT_ANCHOR_NONE = 0,
    FOSSIL_FI_LAYOUT_ANCHOR_LEFT = 1,
    FOSSIL_FI_LAYOUT_ANCHOR_RIGHT = 2,
    FOSSIL_FI_LAYOUT_ANCHOR_TOP = 4,
    FOSSIL_FI_LAYOUT_ANCHOR_BOTTOM = 8,
    FOSSIL_FI_LAYOUT_ANCHOR_CENTER = 16,
    FOSSIL_FI_LAYOUT_ANCHOR_TOP_LEFT = FOSSIL_FI_LAYOUT_ANCHOR_TOP | FOSSIL_FI_LAYOUT_ANCHOR_LEFT,
    FOSSIL_FI_LAYOUT_ANCHOR_TOP_RIGHT = FOSSIL_FI_LAYOUT_ANCHOR_TOP | FOSSIL_FI_LAYOUT_ANCHOR_RIGHT,
    FOSSIL_FI_LAYOUT_ANCHOR_BOTTOM_LEFT = FOSSIL_FI_LAYOUT_ANCHOR_BOTTOM | FOSSIL_FI_LAYOUT_ANCHOR_LEFT,
    FOSSIL_FI_LAYOUT_ANCHOR_BOTTOM_RIGHT = FOSSIL_FI_LAYOUT_ANCHOR_BOTTOM | FOSSIL_FI_LAYOUT_ANCHOR_RIGHT
} fossil_fi_layout_anchor_t;

typedef struct fossil_fi_layout {
    fossil_fi_layout_kind_t kind;
    int                     x, y, width, height;
    int                     gap;           /* spacing; defaults to 1 */
    int                     columns;       /* grid columns; defaults to 1 */
    int                     flex_grow;     /* default flex grow factor */
    int                     flex_shrink;   /* default flex shrink factor */
    int                     auto_layout;   /* reflow automatically after resize */
    fossil_fi_widget_t    **children;       /* borrowed child pointers */
    int                     child_count;   /* number of stored children */
    int                     child_capacity;/* allocated pointer capacity */
} fossil_fi_layout_t;

/**
 * @brief Create a layout with the specified kind and bounds.
 * @param layout Pointer to the layout to initialize.
 * @param kind Layout kind to use.
 * @param x Horizontal position of the layout.
 * @param y Vertical position of the layout.
 * @param width Width of the layout.
 * @param height Height of the layout.
 * @return 0 on success; -1 for a null layout or allocation failure.
 * @note Initializes gap to 1 and columns to 1, and allocates an initial
 *       capacity for eight child pointers. The children themselves are not
 *       initialized or owned by the layout. The layout must remain valid
 *       while in use.
 */
int32_t fossil_fi_layout_create(fossil_fi_layout_t *layout,
                                fossil_fi_layout_kind_t kind,
                                int x, int y, int width, int height);

/**
 * @brief Destroy a layout and release its allocated resources.
 * @param layout Pointer to the layout to destroy.
 * @return void
 * @note Frees the child-pointer array and clears the layout. Child widgets
 *       are not destroyed. Passing NULL is a no-op.
 */
void fossil_fi_layout_destroy(fossil_fi_layout_t *layout);

/**
 * @brief Add a child widget to a layout.
 * @param layout Pointer to the layout that receives the child.
 * @param child Pointer to the child widget to add.
 * @return 0 on success; -1 for invalid arguments, inconsistent storage state,
 *         capacity overflow, or allocation failure.
 * @note Stores a borrowed child pointer. The pointer array starts at capacity
 *       eight and grows geometrically as needed; the child is not owned.
 */
int32_t fossil_fi_layout_add(fossil_fi_layout_t *layout, fossil_fi_widget_t *child);

/**
 * @brief Recompute child positions according to the layout rules.
 * @param layout Pointer to the layout to reflow.
 * @return void
 * @note Null children are skipped. Horizontal and vertical layouts distribute
 *       positive remaining space among children whose corresponding size is
 *       zero, shrink positive sizes proportionally when they exceed available
 *       space, and center children on the cross-axis. Grid layout uses at least
 *       one column, divides available width among columns, centers each child
 *       horizontally in its cell, and advances rows by the tallest child plus
 *       the gap. Non-positive gaps are treated as zero. Resulting coordinates
 *       are clamped to the int range. Call after changing bounds, layout
 *       settings, or child dimensions.
 */
void fossil_fi_layout_reflow(fossil_fi_layout_t *layout);

/**
 * @brief Draw all children in a layout.
 * @param layout Pointer to the layout to draw.
 * @param screen Pointer to the screen that receives the layout output.
 * @return void
 * @note Draws each non-null child up to the smaller of child_count and
 *       child_capacity, in stored order, using its current position. This does
 *       not automatically reflow the layout.
 */
void fossil_fi_layout_draw(fossil_fi_layout_t *layout, fossil_fi_screen_t *screen);

#ifdef __cplusplus
} /* extern "C" */

namespace fossil::fi {

    class Layout {
    public:
        /**
         * @brief Initialize a layout with the specified kind and bounds.
         * @param kind Layout kind to use.
         * @param x Horizontal position of the layout.
         * @param y Vertical position of the layout.
         * @param w Width of the layout.
         * @param h Height of the layout.
         * @return None.
         * @note Uses the C API defaults (gap 1, one grid column, initial
         *       capacity eight). Initialization status is not exposed by this
         *       constructor; on allocation failure, later operations are no-ops
         *       or report failure as defined by the C API.
         */
        Layout(fossil_fi_layout_kind_t kind, int x, int y, int w, int h) {
            fossil_fi_layout_create(&layout_, kind, x, y, w, h);
        }

        /**
         * @brief Destroy the layout and release its resources.
         * @param None.
         * @return None.
         * @note Frees layout storage only; child widgets are not destroyed.
         */
        ~Layout() { fossil_fi_layout_destroy(&layout_); }

        /**
         * @brief Disable copy construction.
         * @param other Layout to copy from.
         * @return None.
         * @note Layout instances cannot be copied.
         */
        Layout(const Layout&) = delete;

        /**
         * @brief Disable copy assignment.
         * @param other Layout to copy from.
         * @return Reference to this layout; assignment is unavailable.
         * @note Layout instances cannot be copied.
         */
        Layout& operator=(const Layout&) = delete;

        /**
         * @brief Add a child widget to the layout.
         * @param child Pointer to the child widget to add.
         * @return Status code indicating success or failure.
         * @note Stores a borrowed pointer. The backing array grows as needed;
         *       returns 0 on success and -1 on invalid state or allocation
         *       failure.
         */
        int32_t add(fossil_fi_widget_t *child) {
            return fossil_fi_layout_add(&layout_, child);
        }

        /**
         * @brief Recompute child positions according to the layout rules.
         * @param None.
         * @return None.
         * @note Applies the C layout rules: horizontal/vertical layouts distribute
         *       free space to zero-sized children, shrink oversized children,
         *       and center on the cross-axis; grid layout places children in
         *       rows using the configured column count. Null children are
         *       skipped and non-positive gaps are treated as zero.
         */
        void reflow() { fossil_fi_layout_reflow(&layout_); }

        /**
         * @brief Draw all children in the layout.
         * @param screen Screen that receives the layout output.
         * @return None.
         * @note Draws non-null children in stored order at their current
         *       positions; call reflow() separately when positions need updating.
         */
        void draw(Screen& screen) { fossil_fi_layout_draw(&layout_, screen.handle()); }

        /**
         * @brief Get the underlying C layout handle.
         * @param None.
         * @return Pointer to the underlying layout.
         * @note The returned pointer is valid only while this object exists.
         */
        fossil_fi_layout_t* handle() { return &layout_; }

    private:
        fossil_fi_layout_t layout_{};
    };

} /* namespace fossil::fi */

#endif /* __cplusplus */

#endif /* FOSSIL_FI_LAYOUT_H */
