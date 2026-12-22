/**
 * -----------------------------------------------------------------------------
 * Project: Fossil Logic — Fossil Fi (Friendly Interface)
 *
 * Window / panel abstraction with borders, title, visibility, focus,
 * modal behavior, and z-order.
 *
 * Licensed under the Apache License, Version 2.0.
 * Author: Michael Gene Brockus (Dreamer)
 * Copyright (C) 2013-Current Fossil Logic. All rights reserved.
 * -----------------------------------------------------------------------------
 */
#ifndef FOSSIL_FI_WINDOW_H
#define FOSSIL_FI_WINDOW_H

#include "screen.h"
#include "style.h"
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct fossil_fi_window {
    int               x, y;          /* top-left on screen (0-based) */
    int               width, height;
    char             *title;
    bool              border;
    bool              visible;
    int               z;             /* higher = on top */
    fossil_fi_style_t border_style;
    fossil_fi_style_t title_style;
    fossil_fi_screen_t *content;     /* private buffer for window content */
} fossil_fi_window_t;

/**
 * @brief Create a window and allocate its content buffer.
 * @param win Window structure to initialize.
 * @param x Top-left horizontal screen position.
 * @param y Top-left vertical screen position.
 * @param width Window width in cells.
 * @param height Window height in cells.
 * @param title Window title, or NULL for no title.
 * @param border Whether to draw a border; bordered content is width-2 by height-2.
 * @return 0 on success, or a nonzero error code.
 * @note The content buffer matches the interior dimensions when bordered.
 *       A successful creation makes the window visible, resets its styles,
 *       and attempts to register it for draw-all and focus traversal. A
 *       registered window receives the next automatic z value. The title is
 *       copied; if title allocation fails, creation can still succeed without
 *       a title.
 */
int32_t fossil_fi_window_create(fossil_fi_window_t *win,
                                int x, int y, int width, int height,
                                const char *title, bool border);

/**
 * @brief Release a window's owned resources.
 * @param win Window to destroy.
 * @return Nothing.
 * @note The window should have been initialized before destruction. Destroying
 *       it unregisters it and clears focused/modal state if it owns either.
 */
void fossil_fi_window_destroy(fossil_fi_window_t *win);

/**
 * @brief Move the window to a new screen position.
 * @param win Window to move.
 * @param x New top-left horizontal screen position.
 * @param y New top-left vertical screen position.
 * @return Nothing.
 * @note The window dimensions are unchanged. Moving does not change z-order.
 */
void fossil_fi_window_move(fossil_fi_window_t *win, int x, int y);

/**
 * @brief Resize the window and its content buffer.
 * @param win Window to resize.
 * @param width New window width in cells.
 * @param height New window height in cells.
 * @return Nothing.
 * @note A bordered window's content excludes its border cells. The overlapping
 *       part of the old content is preserved; newly allocated cells are zeroed.
 */
void fossil_fi_window_resize(fossil_fi_window_t *win, int width, int height);

/**
 * @brief Make a window visible.
 * @param win Window to show; NULL is ignored.
 * @return Nothing.
 * @note Showing a window does not automatically focus it.
 */
void fossil_fi_window_show(fossil_fi_window_t *win);

/**
 * @brief Hide a window.
 * @param win Window to hide; NULL is ignored.
 * @return Nothing.
 * @note Hiding the focused window clears focus. Hiding the modal window does
 *       not clear its modal state.
 */
void fossil_fi_window_hide(fossil_fi_window_t *win);

/**
 * @brief Give focus to a window when permitted.
 * @param win Window to focus.
 * @return Nothing.
 * @note Only visible windows can receive focus, and while a modal window is
 *       active only that window can be focused.
 */
void fossil_fi_window_focus(fossil_fi_window_t *win);

/**
 * @brief Get the currently focused window.
 * @return The focused window, or NULL if none is focused.
 */
fossil_fi_window_t *fossil_fi_window_focused(void);

/**
 * @brief Focus the next eligible registered window.
 * @return Nothing.
 * @note Traversal follows the internal registration list and skips hidden
 *       windows. If a modal window is active, it is the only eligible window.
 */
void fossil_fi_window_focus_next(void);

/**
 * @brief Set or clear a window's modal state.
 * @param win Window to make modal, or NULL when clearing modal state.
 * @param modal True to activate modal state; false to clear it when win is the
 *              current modal window, or unconditionally when win is NULL.
 * @return Nothing.
 * @note Only a visible window can become modal. Activating modal state also
 *       focuses that window. While modal, other windows are not drawn and
 *       cannot receive focus.
 */
void fossil_fi_window_set_modal(fossil_fi_window_t *win, bool modal);

/**
 * @brief Set a window's z-order value.
 * @param win Window whose z-order is changed.
 * @param z Higher values are drawn later and appear on top.
 * @return Nothing.
 * @note Registered windows receive an initial increasing z value at creation.
 */
void fossil_fi_window_set_z(fossil_fi_window_t *win, int32_t z);

/**
 * @brief Draw the window, including its border and content, onto a screen.
 * @param win Window to draw.
 * @param screen Destination screen.
 * @return Nothing.
 * @note Drawing is clipped to the destination screen bounds. Hidden windows
 *       and, while modal state is active, non-modal windows are not drawn.
 */
void fossil_fi_window_draw(fossil_fi_window_t *win, fossil_fi_screen_t *screen);

/**
 * @brief Draw all registered windows onto a screen in ascending z order.
 * @param screen Destination screen.
 * @return Nothing.
 * @note Higher-z windows are drawn later and appear on top. If a modal window
 *       is active, only that window is drawn. Equal z values have no guaranteed
 *       relative ordering.
 */
void fossil_fi_window_draw_all(fossil_fi_screen_t *screen);

/**
 * @brief Get the window's content screen.
 * @param win Window whose content screen is requested.
 * @return The content screen, or NULL if unavailable.
 * @note Callers can draw directly into the returned screen.
 */
fossil_fi_screen_t *fossil_fi_window_content(fossil_fi_window_t *win);

#ifdef __cplusplus
} /* extern "C" */

#include <string>

namespace fossil::fi {

    class Window {
    public:
        /**
         * @brief Construct and initialize a window.
         * @param x Top-left horizontal screen position.
         * @param y Top-left vertical screen position.
         * @param w Window width in cells.
         * @param h Window height in cells.
         * @param title Window title, or an empty string for no title.
         * @param border Whether to draw a border around the window.
         * @return Nothing.
         * @note The window owns and manages its content screen buffer.
         */
        Window(int x, int y, int w, int h, const std::string& title = "", bool border = true) {
            fossil_fi_window_create(&win_, x, y, w, h, title.c_str(), border);
        }

        /**
         * @brief Destroy the window and release its owned resources.
         * @return Nothing.
         * @note The window content screen is released during destruction.
         */
        ~Window() { fossil_fi_window_destroy(&win_); }

        Window(const Window&) = delete;
        Window& operator=(const Window&) = delete;

        /**
         * @brief Move the window to a new screen position.
         * @param x New top-left horizontal screen position.
         * @param y New top-left vertical screen position.
         * @return Nothing.
         * @note The window dimensions remain unchanged.
         */
        void move(int x, int y) { fossil_fi_window_move(&win_, x, y); }

        /**
         * @brief Resize the window and its content buffer.
         * @param w New window width in cells.
         * @param h New window height in cells.
         * @return Nothing.
         * @note A bordered window reserves border cells outside its content.
         */
        void resize(int w, int h) { fossil_fi_window_resize(&win_, w, h); }

        /** @brief Move the window by a keyboard-style offset. */
        void move_by(int dx, int dy) { move(win_.x + dx, win_.y + dy); }

        /** @brief Resize the window by a keyboard-style offset. */
        void resize_by(int dw, int dh) { resize(win_.width + dw, win_.height + dh); }

        /**
         * @brief Begin pointer interaction, starting a title-bar drag or resize.
         * @return True when the pointer hit a draggable title bar or resize corner.
         * @note The resize handle is the bottom-right cell; title dragging uses
         *       the top border row (or the top content row when borderless).
         */
        bool pointer_down(int x, int y) {
            if (x == win_.x + win_.width - 1 && y == win_.y + win_.height - 1) {
                pointer_mode_ = PointerMode::Resize;
            } else if (y == win_.y && x >= win_.x && x < win_.x + win_.width) {
                pointer_mode_ = PointerMode::Move;
            } else {
                pointer_mode_ = PointerMode::None;
                return false;
            }
            pointer_x_ = x;
            pointer_y_ = y;
            pointer_window_x_ = win_.x;
            pointer_window_y_ = win_.y;
            pointer_width_ = win_.width;
            pointer_height_ = win_.height;
            return true;
        }

        /** @brief Update an active pointer drag or resize. */
        void pointer_move(int x, int y) {
            if (pointer_mode_ == PointerMode::Move) {
                move(pointer_window_x_ + x - pointer_x_, pointer_window_y_ + y - pointer_y_);
            } else if (pointer_mode_ == PointerMode::Resize) {
                resize(pointer_width_ + x - pointer_x_, pointer_height_ + y - pointer_y_);
            }
        }

        /** @brief End pointer interaction. */
        void pointer_up() { pointer_mode_ = PointerMode::None; }

        /**
         * @brief Maximize this window to the supplied canvas dimensions.
         * @param canvas_width Width of the available canvas in cells.
         * @param canvas_height Height of the available canvas in cells.
         * @note The previous geometry is saved once and can be recovered with restore().
         */
        void maximize(int canvas_width, int canvas_height) {
            if (!geometry_saved_) {
                restore_x_ = win_.x;
                restore_y_ = win_.y;
                restore_width_ = win_.width;
                restore_height_ = win_.height;
                geometry_saved_ = true;
            }
            move(0, 0);
            resize(canvas_width, canvas_height);
            show();
        }

        /** @brief Minimize by hiding the window; its geometry is preserved. */
        void minimize() { hide(); }

        /** @brief Restore saved geometry, if maximized, and make the window visible. */
        void restore() {
            if (geometry_saved_) {
                move(restore_x_, restore_y_);
                resize(restore_width_, restore_height_);
                geometry_saved_ = false;
            }
            show();
        }

        /** @brief Make this window visible without changing its focus. */
        void show() { fossil_fi_window_show(&win_); }

        /** @brief Hide this window; hiding it clears focus if it was focused. */
        void hide() { fossil_fi_window_hide(&win_); }

        /** @brief Request focus, subject to visibility and modal state. */
        void focus() { fossil_fi_window_focus(&win_); }

        /** @brief Set this window's z-order; higher values draw on top. */
        void set_z(int32_t z) { fossil_fi_window_set_z(&win_, z); }

        /** @brief Make this visible window modal, or clear its modal state. */
        void set_modal(bool modal = true) { fossil_fi_window_set_modal(&win_, modal); }

        /**
         * @brief Draw the window onto a destination screen.
         * @param screen Destination screen.
         * @return Nothing.
         * @note Drawing includes the window border, title, and content.
         */
        void draw(Screen& screen) { fossil_fi_window_draw(&win_, screen.handle()); }

        /** @brief Draw all registered windows onto a destination screen. */
        static void draw_all(Screen& screen) { fossil_fi_window_draw_all(screen.handle()); }

        /** @brief Focus the next eligible registered window. */
        static void focus_next() { fossil_fi_window_focus_next(); }

        /** @brief Get the underlying structure of the currently focused window. */
        static fossil_fi_window_t* focused_handle() { return fossil_fi_window_focused(); }

        /**
         * @brief Get the window's content screen.
         * @return The content screen, or NULL if unavailable.
         * @note Callers can draw directly into the returned screen.
         */
        fossil_fi_screen_t* content() { return fossil_fi_window_content(&win_); }

        /**
         * @brief Get the underlying C window structure.
         * @return A pointer to the window structure.
         * @note The returned pointer is owned by this Window object.
         */
        fossil_fi_window_t* handle() { return &win_; }

    private:
        enum class PointerMode { None, Move, Resize };

        fossil_fi_window_t win_{};
        PointerMode pointer_mode_ = PointerMode::None;
        int pointer_x_ = 0, pointer_y_ = 0;
        int pointer_window_x_ = 0, pointer_window_y_ = 0;
        int pointer_width_ = 0, pointer_height_ = 0;
        int restore_x_ = 0, restore_y_ = 0;
        int restore_width_ = 0, restore_height_ = 0;
        bool geometry_saved_ = false;
    };

} /* namespace fossil::fi */

#endif /* __cplusplus */

#endif /* FOSSIL_FI_WINDOW_H */
