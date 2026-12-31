/**
 * -----------------------------------------------------------------------------
 * Project: Fossil Logic — Fossil Fi (Friendly Interface)
 *
 * Canvas — 2D cell-based drawing primitives that give the library the
 * “appearance of 2D graphics” while remaining fully text/terminal based.
 *
 * Licensed under the Apache License, Version 2.0.
 * Author: Michael Gene Brockus (Dreamer)
 * Copyright (C) 2013-Current Fossil Logic. All rights reserved.
 * -----------------------------------------------------------------------------
 */
#ifndef FOSSIL_FI_CANVAS_H
#define FOSSIL_FI_CANVAS_H

#include "screen.h"
#include "style.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct fossil_fi_canvas {
    fossil_fi_screen_t *target;   /* usually a screen or window content */
    fossil_fi_style_t   default_style; /* used when a draw call has no style */
} fossil_fi_canvas_t;

/**
 * @brief Bind a canvas to an existing screen or window content screen.
 * @param canvas Canvas instance to initialize.
 * @param target Screen to which the canvas is bound.
 * @return No return value. A null canvas is ignored.
 * @note Initializes the target and resets the default style. The target must
 *       remain valid while the canvas is used; a null target leaves drawing
 *       operations as no-ops.
 */
void fossil_fi_canvas_init(fossil_fi_canvas_t *canvas, fossil_fi_screen_t *target);

/**
 * @brief Draw a single character or codepoint at a canvas position.
 * @param c Canvas used for drawing.
 * @param x Horizontal position of the character.
 * @param y Vertical position of the character.
 * @param codepoint Unicode codepoint to draw.
 * @param style Style applied to the character, or NULL to use the canvas
 *              default style.
 * @return No return value. Invalid canvases (including a null target) are
 *         ignored.
 * @note Coordinates are passed to the screen as row=y, column=x. Screen
 *       clipping is handled by fossil_fi_screen_put.
 */
void fossil_fi_canvas_put(fossil_fi_canvas_t *c, int x, int y,
                          uint32_t codepoint, const fossil_fi_style_t *style);

/**
 * @brief Draw a horizontal line on a canvas.
 * @param c Canvas used for drawing.
 * @param x Horizontal starting position.
 * @param y Vertical position of the line.
 * @param length Number of characters to draw.
 * @param ch Character or codepoint used to draw the line.
 * @param style Style applied to the line, or NULL to use the canvas default.
 * @return No return value. Invalid canvases are ignored; non-positive lengths
 *         draw nothing.
 * @note Each cell is drawn through fossil_fi_canvas_put, so screen clipping
 *       is handled by the target screen.
 */
void fossil_fi_canvas_hline(fossil_fi_canvas_t *c, int x, int y, int length,
                            uint32_t ch, const fossil_fi_style_t *style);

/**
 * @brief Draw a vertical line on a canvas.
 * @param c Canvas used for drawing.
 * @param x Horizontal position of the line.
 * @param y Vertical starting position.
 * @param length Number of characters to draw.
 * @param ch Character or codepoint used to draw the line.
 * @param style Style applied to the line, or NULL to use the canvas default.
 * @return No return value. Invalid canvases are ignored; non-positive lengths
 *         draw nothing.
 * @note Each cell is drawn through fossil_fi_canvas_put, so screen clipping
 *       is handled by the target screen.
 */
void fossil_fi_canvas_vline(fossil_fi_canvas_t *c, int x, int y, int length,
                            uint32_t ch, const fossil_fi_style_t *style);

/**
 * @brief Draw a rectangle outline or a filled rectangle.
 * @param c Canvas used for drawing.
 * @param x Horizontal position of the rectangle.
 * @param y Vertical position of the rectangle.
 * @param w Width of the rectangle.
 * @param h Height of the rectangle.
 * @param ch Character or codepoint used to draw the rectangle.
 * @param style Style applied to the rectangle, or NULL to use the canvas
 *              default.
 * @param filled True to fill the rectangle, false to draw its outline.
 * @return No return value. Invalid canvases or non-positive dimensions draw
 *         nothing.
 * @note Filled rectangles are drawn as horizontal lines. Outlines draw the
 *       horizontal edges and vertical sides; overlapping corners are written
 *       more than once. Cell clipping is delegated to the target screen.
 */
void fossil_fi_canvas_rect(fossil_fi_canvas_t *c, int x, int y, int w, int h,
                           uint32_t ch, const fossil_fi_style_t *style, bool filled);

/**
 * @brief Draw text at a canvas position.
 * @param c Canvas used for drawing.
 * @param x Horizontal starting position.
 * @param y Vertical position of the text.
 * @param text Null-terminated text string to draw.
 * @param style Style applied to the text, or NULL to use the canvas default.
 * @return No return value. Invalid canvases or a null text pointer are ignored.
 * @note Text is passed to fossil_fi_screen_puts using row=y, column=x, so
 *       text clipping and interpretation follow the screen implementation.
 */
void fossil_fi_canvas_text(fossil_fi_canvas_t *c, int x, int y,
                           const char *text, const fossil_fi_style_t *style);

/**
 * @brief Copy a rectangular block of cells onto a canvas.
 * @param c Canvas receiving the copied cells.
 * @param dest_x Horizontal destination position.
 * @param dest_y Vertical destination position.
 * @param src Pointer to a row-major source cell buffer. Each cell's codepoint
 *            and style are copied as-is.
 * @param src_w Width of the source block in cells.
 * @param src_h Height of the source block in cells.
 * @return No return value. Invalid canvases, a null source, or non-positive
 *         source dimensions are ignored.
 * @note Destination coordinates use x=column and y=row. Each cell is sent to
 *       fossil_fi_screen_put, which owns clipping.
 */
void fossil_fi_canvas_blit(fossil_fi_canvas_t *c,
                           int dest_x, int dest_y,
                           const fossil_fi_cell_t *src,
                           int src_w, int src_h);

/** Cursor shapes for terminal-style and artistic cursors. */
typedef enum {
    FOSSIL_FI_CURSOR_BLOCK = 0,   /**< Full cell reverse / solid block. */
    FOSSIL_FI_CURSOR_UNDERLINE,   /**< Bottom underline. */
    FOSSIL_FI_CURSOR_BAR,         /**< Left vertical bar. */
    FOSSIL_FI_CURSOR_HOLLOW,      /**< Hollow box outline. */
    FOSSIL_FI_CURSOR_CUSTOM       /**< Use the supplied codepoint. */
} fossil_fi_cursor_shape_t;

/**
 * @brief Draw a cursor at a canvas position.
 * @param c Canvas used for drawing.
 * @param x Horizontal position.
 * @param y Vertical position.
 * @param shape Cursor shape.
 * @param style Style applied (REVERSE is typical for BLOCK).
 * @param custom_cp Codepoint used when shape is CUSTOM (ignored otherwise).
 * @param visible When false the call is a no-op (useful for blink control).
 */
void fossil_fi_canvas_draw_cursor(fossil_fi_canvas_t *c, int x, int y,
                                  fossil_fi_cursor_shape_t shape,
                                  const fossil_fi_style_t *style,
                                  uint32_t custom_cp, bool visible);

/**
 * @brief Draw a raised or sunken bevelled rectangle (pseudo-3D).
 * @param c Canvas used for drawing.
 * @param x Horizontal position of the rectangle.
 * @param y Vertical position of the rectangle.
 * @param w Width in cells.
 * @param h Height in cells.
 * @param raised True for raised (light top/left), false for sunken.
 * @param style Base style; bold/dim attributes are applied for the bevel.
 */
void fossil_fi_canvas_draw_bevel(fossil_fi_canvas_t *c, int x, int y, int w, int h,
                                 bool raised, const fossil_fi_style_t *style);

/**
 * @brief Draw a simple cell-based "sprite" / artwork block.
 * @param c Canvas used for drawing.
 * @param dest_x Horizontal destination.
 * @param dest_y Vertical destination.
 * @param art Null-terminated rows of UTF-8 / ASCII art (array of strings).
 * @param rows Number of rows in the art array.
 * @param style Style applied to every cell, or NULL for canvas default.
 * @note Each string is drawn as one row; longer rows are truncated by the
 *       screen. Empty or null rows are skipped.
 */
void fossil_fi_canvas_draw_art(fossil_fi_canvas_t *c, int dest_x, int dest_y,
                               const char *const *art, int rows,
                               const fossil_fi_style_t *style);

#ifdef __cplusplus
} /* extern "C" */

namespace fossil::fi {

    class Canvas {
    public:
        /**
         * @brief Construct a canvas bound to a screen.
         * @param screen Screen to which the canvas is bound.
         * @return No return value.
         * @note Initializes the default style and binds to the screen handle;
         *       the screen must outlive canvas use.
         */
        explicit Canvas(Screen& screen) {
            fossil_fi_canvas_init(&canvas_, screen.handle());
        }

        /**
         * @brief Construct a canvas bound to a target screen.
         * @param target Pointer to the screen to which the canvas is bound.
         * @return No return value.
         * @note Initializes the default style. A null target makes drawing
         *       operations no-ops; a non-null target must outlive canvas use.
         */
        explicit Canvas(fossil_fi_screen_t *target) {
            fossil_fi_canvas_init(&canvas_, target);
        }

        /**
         * @brief Draw a single character or codepoint at a canvas position.
         * @param x Horizontal position of the character.
         * @param y Vertical position of the character.
         * @param cp Unicode codepoint to draw.
         * @param style Style applied to the character.
         * @return No return value. The operation is ignored if the canvas has
         *         no target; screen clipping is delegated to the screen.
         */
        void put(int x, int y, uint32_t cp, const Style& style) {
            fossil_fi_canvas_put(&canvas_, x, y, cp, style.handle());
        }

        /**
         * @brief Draw a horizontal line on the canvas.
         * @param x Horizontal starting position.
         * @param y Vertical position of the line.
         * @param len Number of characters to draw.
         * @param ch Character or codepoint used to draw the line.
         * @param style Style applied to the line.
         * @return No return value.
         * @note Non-positive lengths draw nothing. Cell clipping is delegated
         *       to the target screen.
         */
        void hline(int x, int y, int len, uint32_t ch, const Style& style) {
            fossil_fi_canvas_hline(&canvas_, x, y, len, ch, style.handle());
        }

        /**
         * @brief Draw a vertical line on the canvas.
         * @param x Horizontal position of the line.
         * @param y Vertical starting position.
         * @param len Number of characters to draw.
         * @param ch Character or codepoint used to draw the line.
         * @param style Style applied to the line.
         * @return No return value.
         * @note Non-positive lengths draw nothing. Cell clipping is delegated
         *       to the target screen.
         */
        void vline(int x, int y, int len, uint32_t ch, const Style& style) {
            fossil_fi_canvas_vline(&canvas_, x, y, len, ch, style.handle());
        }

        /**
         * @brief Draw a rectangle outline or a filled rectangle.
         * @param x Horizontal position of the rectangle.
         * @param y Vertical position of the rectangle.
         * @param w Width of the rectangle.
         * @param h Height of the rectangle.
         * @param ch Character or codepoint used to draw the rectangle.
         * @param style Style applied to the rectangle.
         * @param filled True to fill the rectangle, false to draw its outline.
         * @return No return value.
         * @note Non-positive dimensions draw nothing. Filled rectangles use
         *       horizontal lines; outlines use horizontal and vertical edges.
         */
        void rect(int x, int y, int w, int h, uint32_t ch, const Style& style, bool filled = false) {
            fossil_fi_canvas_rect(&canvas_, x, y, w, h, ch, style.handle(), filled);
        }

        /**
         * @brief Draw text at a canvas position.
         * @param x Horizontal starting position.
         * @param y Vertical position of the text.
         * @param str Null-terminated text string to draw.
         * @param style Style applied to the text.
         * @return No return value.
         * @note A null string is ignored; text clipping follows the screen
         *       implementation.
         */
        void text(int x, int y, const char *str, const Style& style) {
            fossil_fi_canvas_text(&canvas_, x, y, str, style.handle());
        }

        /**
         * @brief Copy a row-major cell block onto the canvas.
         * @param dest_x Destination horizontal position.
         * @param dest_y Destination vertical position.
         * @param src Source cell buffer; cell styles and codepoints are copied.
         * @param src_w Source width in cells.
         * @param src_h Source height in cells.
         * @return No return value. Invalid input or non-positive dimensions
         *         are ignored; clipping is handled by the target screen.
         */
        void blit(int dest_x, int dest_y, const fossil_fi_cell_t *src,
                  int src_w, int src_h) {
            fossil_fi_canvas_blit(&canvas_, dest_x, dest_y, src, src_w, src_h);
        }

        /**
         * @brief Draw a cursor at a canvas position.
         * @param x Horizontal position.
         * @param y Vertical position.
         * @param shape Cursor shape to draw.
         * @param style Style applied to the cursor.
         * @param custom_cp Codepoint used for a custom cursor.
         * @param visible False to skip drawing, for example during blinking.
         * @return No return value.
         */
        void draw_cursor(int x, int y, fossil_fi_cursor_shape_t shape,
                 const Style& style, uint32_t custom_cp = 0,
                 bool visible = true) {
            fossil_fi_canvas_draw_cursor(&canvas_, x, y, shape, style.handle(),
                         custom_cp, visible);
        }

        /**
         * @brief Draw a raised or sunken bevelled rectangle.
         * @param x Horizontal position of the rectangle.
         * @param y Vertical position of the rectangle.
         * @param w Width in cells.
         * @param h Height in cells.
         * @param raised True for raised, false for sunken.
         * @param style Base style for the bevel.
         * @return No return value.
         */
        void bevel(int x, int y, int w, int h, bool raised,
               const Style& style) {
            fossil_fi_canvas_draw_bevel(&canvas_, x, y, w, h, raised,
                        style.handle());
        }

        /**
         * @brief Draw a cell-based artwork block.
         * @param dest_x Horizontal destination.
         * @param dest_y Vertical destination.
         * @param art Null-terminated rows of artwork.
         * @param rows Number of rows in the artwork array.
         * @param style Style applied to every cell.
         * @return No return value.
         */
        void draw_art(int dest_x, int dest_y, const char *const *art, int rows,
                  const Style& style) {
            fossil_fi_canvas_draw_art(&canvas_, dest_x, dest_y, art, rows,
                          style.handle());
        }

        /**
         * @brief Get the underlying C canvas handle.
         * @param None.
         * @return Pointer to the underlying fossil_fi_canvas_t instance.
         * @note The returned handle remains owned by this Canvas instance.
         */
        fossil_fi_canvas_t* handle() { return &canvas_; }

    private:
        fossil_fi_canvas_t canvas_{};
    };

} /* namespace fossil::fi */

#endif /* __cplusplus */

#endif /* FOSSIL_FI_CANVAS_H */
