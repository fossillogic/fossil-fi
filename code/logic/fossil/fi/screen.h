/**
 * -----------------------------------------------------------------------------
 * Project: Fossil Logic — Fossil Fi (Friendly Interface)
 *
 * Double-buffered screen surface. Provides the foundation for flicker-free
 * rendering and the “2D graphics” composition model.
 *
 * Licensed under the Apache License, Version 2.0.
 * Author: Michael Gene Brockus (Dreamer)
 * Copyright (C) 2013-Current Fossil Logic. All rights reserved.
 * -----------------------------------------------------------------------------
 */
#ifndef FOSSIL_FI_SCREEN_H
#define FOSSIL_FI_SCREEN_H

#include "terminal.h"
#include "style.h"
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct fossil_fi_cell {
    uint32_t          codepoint;   /* Unicode code point (or ASCII) */
    fossil_fi_style_t style;
} fossil_fi_cell_t;

typedef struct fossil_fi_damage {
    int  top;
    int  left;
    int  bottom; /* exclusive */
    int  right;  /* exclusive */
    bool valid;
} fossil_fi_damage_t;

typedef struct fossil_fi_screen {
    fossil_fi_terminal_t *this_term;
    int                   rows;
    int                   cols;
    fossil_fi_cell_t     *front;   /* currently displayed */
    fossil_fi_cell_t     *back;    /* drawing target */
    bool                  dirty;    /* true when back differs from front */
    fossil_fi_damage_t    damage;   /* pending changed-cell bounds */
    uint32_t              refresh_interval_ms; /* 0 disables throttling */
    uint64_t              last_refresh_ms; /* internal monotonic timestamp */
} fossil_fi_screen_t;

/**
 * @brief Construct the default empty cell.
 * @return A cell containing a space with a reset style.
 * @note Used for initial buffers and as the default clear-fill cell.
 */
fossil_fi_cell_t fossil_fi_screen_empty_cell(void);

/**
 * @brief Compare two cells exactly.
 * @param a First cell, or NULL.
 * @param b Second cell, or NULL.
 * @return Nonzero when both pointers are non-NULL and their contents match;
 *         otherwise 0.
 * @note Comparison includes codepoint and complete style storage.
 */
int fossil_fi_screen_cells_equal(const fossil_fi_cell_t *a,
                                 const fossil_fi_cell_t *b);

/**
 * @brief Recalculate a screen's dirty state from its front and back buffers.
 * @param screen Screen whose state is recalculated.
 * @return None.
 * @note dirty becomes true at the first differing cell and false only when
 *       every front/back pair matches. Invalid or unallocated screens are ignored.
 */
void fossil_fi_screen_update_dirty(fossil_fi_screen_t *screen);

/**
 * @brief Add a rectangle to the screen's pending damage region.
 * @param screen Screen whose damage bounds are updated.
 * @param row Zero-based top row.
 * @param col Zero-based left column.
 * @param height Rectangle height in cells.
 * @param width Rectangle width in cells.
 * @return None.
 * @note The rectangle is clipped to screen bounds and unioned with existing
 *       damage. Non-positive dimensions and invalid screens are ignored.
 */
void fossil_fi_screen_damage(fossil_fi_screen_t *screen,
                             int row, int col, int height, int width);

/**
 * @brief Set the minimum interval between screen refreshes.
 * @param screen Screen whose refresh rate is configured.
 * @param interval_ms Minimum interval in milliseconds; zero disables throttling.
 * @return None.
 * @note A throttled refresh defers presentation while retaining pending damage.
 */
void fossil_fi_screen_set_refresh_interval(fossil_fi_screen_t *screen,
                                           uint32_t interval_ms);

/**
 * @brief Validate row and column dimensions before allocation.
 * @param rows Requested row count.
 * @param cols Requested column count.
 * @return Nonzero when dimensions are positive and fit in buffer memory;
 *         otherwise 0.
 */
int fossil_fi_screen_dimensions_valid(int rows, int cols);

/**
 * @brief Create a screen attached to an initialized terminal.
 * @param screen Screen structure to initialize.
 * @param this_term Initialized terminal to attach to.
 * @return 0 on success; a negative value on failure.
 * @note Allocates front and back buffers for the terminal size. If the terminal
 *       has no positive dimensions, the screen defaults to 24 rows by 80 columns.
 *       Both buffers are initialized to empty cells and dirty is set.
 */
int32_t fossil_fi_screen_create(fossil_fi_screen_t *screen,
                                fossil_fi_terminal_t *this_term);

/**
 * @brief Destroy a screen and release its buffers.
 * @param screen Screen to destroy.
 * @return None.
 * @note The attached terminal is not shut down, and the screen pointers are cleared.
 */
void fossil_fi_screen_destroy(fossil_fi_screen_t *screen);

/**
 * @brief Resize screen buffers to match a stable terminal size.
 * @param screen Screen to resize.
 * @return 0 on success, 0 without allocation when size is unchanged, or a
 *         negative value on failure.
 * @note Queries the terminal repeatedly to reject a mixed resize result. A
 *       stable overlapping region of the pending back buffer is preserved;
 *       new and resized cells are invalidated so refresh redraws them.
 */
int32_t fossil_fi_screen_resize(fossil_fi_screen_t *screen);

/**
 * @brief Clear the back buffer to the specified cell.
 * @param screen Screen whose back buffer is cleared.
 * @param fill Cell to use, or NULL for fossil_fi_screen_empty_cell().
 * @return None.
 * @note This changes only the drawing target. Recalculating dirty leaves the
 *       front buffer and terminal display unchanged until refresh.
 */
void fossil_fi_screen_clear(fossil_fi_screen_t *screen,
                            const fossil_fi_cell_t *fill);

/**
 * @brief Put a cell in the back buffer.
 * @param screen Screen whose back buffer is updated.
 * @param row Zero-based row position.
 * @param col Zero-based column position.
 * @param cell Cell to put at the specified position.
 * @return None.
 * @note Negative or out-of-bounds positions and invalid arguments are ignored.
 *       The dirty flag is recalculated from front/back content.
 */
void fossil_fi_screen_put(fossil_fi_screen_t *screen,
                          int row, int col,
                          const fossil_fi_cell_t *cell);

/**
 * @brief Write a string to the back buffer.
 * @param screen Screen whose back buffer is updated.
 * @param row Zero-based starting row.
 * @param col Zero-based starting column.
 * @param str NUL-terminated string to write.
 * @param style Style applied to each written cell, or NULL for reset style.
 * @return None.
 * @note Writing stops at the NUL terminator or screen bounds. A newline advances
 *       to the next row and resets to the original starting column. Input is
 *       decoded as UTF-8 into Unicode code points (malformed sequences become
 *       U+FFFD). Combining marks are skipped in the cell grid; wide glyphs
 *       reserve following columns. Tabs expand to 8-column stops.
 */
void fossil_fi_screen_puts(fossil_fi_screen_t *screen,
                           int row, int col,
                           const char *str,
                           const fossil_fi_style_t *style);

/**
 * @brief Present the back buffer on the terminal.
 * @param screen Screen to refresh.
 * @return 0 on success or when no display change is pending; a negative value
 *         on invalid or unallocated state.
 * @note Resets terminal style, emits only contiguous changed cells by row,
 *       moves the cursor for each run, updates style and front-buffer state,
 *       and recalculates dirty. Each code point is written as UTF-8 (invalid
 *       scalars become U+FFFD). Wide-glyph continuation cells emit a space.
 */
int32_t fossil_fi_screen_refresh(fossil_fi_screen_t *screen);

#ifdef __cplusplus
} /* extern "C" */

namespace fossil::fi {

    class Screen {
    public:
        /**
         * @brief Create a screen attached to the specified terminal.
         * @param this_term Terminal to attach to the screen.
         * @return None.
         * @note Screen creation allocates the front and back buffers.
         */
        explicit Screen(Terminal& this_term) {
            fossil_fi_screen_create(&screen_, this_term.handle());
        }

        /**
         * @brief Destroy the screen and release its buffers.
         * @param None.
         * @return None.
         * @note The destructor does not shut down the attached terminal.
         */
        ~Screen() { fossil_fi_screen_destroy(&screen_); }

        Screen(const Screen&) = delete;
        Screen& operator=(const Screen&) = delete;

        /**
         * @brief Resize the screen buffers to match the terminal size.
         * @param None.
         * @return 0 on success; a negative value on failure.
         * @note Call after the terminal size changes.
         */
        int32_t resize() { return fossil_fi_screen_resize(&screen_); }

        /**
         * @brief Clear the back buffer to the specified cell.
         * @param fill Cell used to fill the buffer, or nullptr for empty cells.
         * @return None.
         * @note The front buffer remains unchanged until refresh.
         */
        void clear(const fossil_fi_cell_t *fill = nullptr) {
            fossil_fi_screen_clear(&screen_, fill);
        }

        /**
         * @brief Put a cell in the back buffer.
         * @param row Zero-based row position.
         * @param col Zero-based column position.
         * @param cell Cell to place at the specified position.
         * @return None.
         * @note Positions outside the screen bounds are ignored.
         */
        void put(int row, int col, const fossil_fi_cell_t& cell) {
            fossil_fi_screen_put(&screen_, row, col, &cell);
        }

        /**
         * @brief Write a string to the back buffer.
         * @param row Zero-based starting row.
         * @param col Zero-based starting column.
         * @param str UTF-8 or ASCII string to write.
         * @param style Style applied to the string.
         * @return None.
         * @note Writing stops when the string or screen bounds are reached.
         */
        void puts(int row, int col, const char *str, const Style& style) {
            fossil_fi_screen_puts(&screen_, row, col, str, style.handle());
        }

        /**
         * @brief Present the back buffer on the terminal.
         * @param None.
         * @return 0 on success; a negative value on failure.
         * @note Emits only changed cells and updates the front buffer.
         */
        int32_t refresh() { return fossil_fi_screen_refresh(&screen_); }

        /**
         * @brief Add a rectangular region to the pending redraw area.
         * @param row Zero-based top row.
         * @param col Zero-based left column.
         * @param height Rectangle height in cells.
         * @param width Rectangle width in cells.
         * @return None.
         */
        void damage(int row, int col, int height, int width) {
            fossil_fi_screen_damage(&screen_, row, col, height, width);
        }

        /**
         * @brief Set an optional minimum interval between refreshes.
         * @param interval_ms Interval in milliseconds; zero disables throttling.
         * @return None.
         */
        void set_refresh_interval(uint32_t interval_ms) {
            fossil_fi_screen_set_refresh_interval(&screen_, interval_ms);
        }

        /**
         * @brief Get the current screen row count.
         * @param None.
         * @return Number of rows in the screen.
         * @note The value reflects the most recent successful resize.
         */
        int rows() const { return screen_.rows; }

        /**
         * @brief Get the current screen column count.
         * @param None.
         * @return Number of columns in the screen.
         * @note The value reflects the most recent successful resize.
         */
        int cols() const { return screen_.cols; }

        /**
         * @brief Get the underlying C screen structure.
         * @param None.
         * @return Pointer to the underlying screen structure.
         * @note The returned pointer remains owned by this Screen object.
         */
        fossil_fi_screen_t* handle() { return &screen_; }

    private:
        fossil_fi_screen_t screen_{};
    };

} /* namespace fossil::fi */

#endif /* __cplusplus */

#endif /* FOSSIL_FI_SCREEN_H */
