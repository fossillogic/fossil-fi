/**
 * -----------------------------------------------------------------------------
 * Project: Fossil Logic — Fossil Fi
 * canvas.c — 2D cell drawing primitives
 * Licensed under Apache-2.0. Copyright (C) 2013-Current Fossil Logic.
 * -----------------------------------------------------------------------------
 */
#include "fossil/fi/canvas.h"
#include <string.h>

static void fossil_fi_canvas_store(fossil_fi_screen_t *target, int x, int y,
                                   const fossil_fi_cell_t *cell)
{
    if (!target || !cell || x < 0 || y < 0 ||
        x >= target->cols || y >= target->rows || !target->back) return;

    target->back[(size_t)y * (size_t)target->cols + (size_t)x] = *cell;
}

void fossil_fi_canvas_init(fossil_fi_canvas_t *canvas, fossil_fi_screen_t *target)
{
    if (!canvas) return;
    canvas->target = target;
    fossil_fi_style_reset(&canvas->default_style);
}

void fossil_fi_canvas_put(fossil_fi_canvas_t *c, int x, int y,
                          uint32_t codepoint, const fossil_fi_style_t *style)
{
    if (!c || !c->target) return;

    fossil_fi_cell_t cell;
    cell.codepoint = codepoint;
    cell.style = style ? *style : c->default_style;

     fossil_fi_canvas_store(c->target, x, y, &cell);
}

void fossil_fi_canvas_hline(fossil_fi_canvas_t *c, int x, int y, int length,
                            uint32_t ch, const fossil_fi_style_t *style)
{
    if (!c || length <= 0) return;

    for (int i = 0; i < length; ++i) {
        /* Avoid overflowing x as the line reaches the end of the integer range. */
        if (i > 0 && x == 2147483647) break;
        fossil_fi_canvas_put(c, x + i, y, ch, style);
    }
}

void fossil_fi_canvas_vline(fossil_fi_canvas_t *c, int x, int y, int length,
                            uint32_t ch, const fossil_fi_style_t *style)
{
    if (!c || length <= 0) return;

    for (int i = 0; i < length; ++i) {
        if (i > 0 && y == 2147483647) break;
        fossil_fi_canvas_put(c, x, y + i, ch, style);
    }
}

void fossil_fi_canvas_rect(fossil_fi_canvas_t *c, int x, int y, int w, int h,
                           uint32_t ch, const fossil_fi_style_t *style, bool filled)
{
    if (!c || w <= 0 || h <= 0) return;

    if (filled) {
        for (int row = 0; row < h; ++row) {
            if (row > 0 && y == 2147483647) break;
            fossil_fi_canvas_hline(c, x, y + row, w, ch, style);
        }
    } else {
        fossil_fi_canvas_hline(c, x, y, w, ch, style);

        if (h > 1) {
            if (y > 2147483647 - (h - 1)) {
                fossil_fi_canvas_vline(c, x, y, h, ch, style);
                if (w > 1)
                    fossil_fi_canvas_vline(c, x, y, h, ch, style);
            } else {
                fossil_fi_canvas_hline(c, x, y + h - 1, w, ch, style);
                fossil_fi_canvas_vline(c, x, y, h, ch, style);
                if (w > 1)
                    fossil_fi_canvas_vline(c, x + w - 1, y, h, ch, style);
            }
        } else {
            fossil_fi_canvas_vline(c, x, y, 1, ch, style);
            if (w > 1)
                fossil_fi_canvas_vline(c, x + w - 1, y, 1, ch, style);
        }
    }
}

void fossil_fi_canvas_text(fossil_fi_canvas_t *c, int x, int y,
                           const char *text, const fossil_fi_style_t *style)
{
    if (!c || !c->target || !text) return;

    fossil_fi_screen_puts(c->target, x, y, text,
                          style ? style : &c->default_style);
}

void fossil_fi_canvas_blit(fossil_fi_canvas_t *c,
                           int dest_x, int dest_y,
                           const fossil_fi_cell_t *src,
                           int src_w, int src_h)
{
    if (!c || !c->target || !src || src_w <= 0 || src_h <= 0) return;

    for (int row = 0; row < src_h; ++row) {
        if (row > 0 && dest_y == 2147483647) break;

        for (int col = 0; col < src_w; ++col) {
            if (col > 0 && dest_x == 2147483647) break;

            size_t index = (size_t)row * (size_t)src_w + (size_t)col;
            fossil_fi_canvas_store(c->target,
                                   dest_x + col,
                                   dest_y + row,
                                   &src[index]);
        }
    }
}

void fossil_fi_canvas_draw_cursor(fossil_fi_canvas_t *c, int x, int y,
                                  fossil_fi_cursor_shape_t shape,
                                  const fossil_fi_style_t *style,
                                  uint32_t custom_cp, bool visible)
{
    if (!c || !c->target || !visible) return;
    const fossil_fi_style_t *s = style ? style : &c->default_style;
    fossil_fi_style_t st = *s;

    switch (shape) {
    case FOSSIL_FI_CURSOR_BLOCK:
        st.attrs |= FOSSIL_FI_ATTR_REVERSE;
        fossil_fi_canvas_put(c, x, y, ' ', &st);
        break;
    case FOSSIL_FI_CURSOR_UNDERLINE:
        st.attrs |= FOSSIL_FI_ATTR_UNDERLINE;
        fossil_fi_canvas_put(c, x, y, ' ', &st);
        break;
    case FOSSIL_FI_CURSOR_BAR:
        fossil_fi_canvas_put(c, x, y, 0x2502u, &st); /* │ */
        break;
    case FOSSIL_FI_CURSOR_HOLLOW:
        fossil_fi_canvas_put(c, x, y, 0x25A1u, &st); /* □ */
        break;
    case FOSSIL_FI_CURSOR_CUSTOM:
        fossil_fi_canvas_put(c, x, y, custom_cp ? custom_cp : 0x2588u, &st);
        break;
    default:
        st.attrs |= FOSSIL_FI_ATTR_REVERSE;
        fossil_fi_canvas_put(c, x, y, ' ', &st);
        break;
    }
}

void fossil_fi_canvas_draw_bevel(fossil_fi_canvas_t *c, int x, int y, int w, int h,
                                 bool raised, const fossil_fi_style_t *style)
{
    if (!c || !c->target || w < 2 || h < 2) return;
    const fossil_fi_style_t *base = style ? style : &c->default_style;
    fossil_fi_style_t light = *base;
    fossil_fi_style_t dark  = *base;
    if (raised) {
        light.attrs |= FOSSIL_FI_ATTR_BOLD;
        dark.attrs  |= FOSSIL_FI_ATTR_DIM;
        dark.attrs  &= ~FOSSIL_FI_ATTR_BOLD;
    } else {
        dark.attrs  |= FOSSIL_FI_ATTR_BOLD;
        light.attrs |= FOSSIL_FI_ATTR_DIM;
        light.attrs &= ~FOSSIL_FI_ATTR_BOLD;
    }

    /* top edge (light when raised) */
    for (int i = 0; i < w; ++i)
        fossil_fi_canvas_put(c, x + i, y, 0x2500u, &light); /* ─ */
    /* bottom edge */
    for (int i = 0; i < w; ++i)
        fossil_fi_canvas_put(c, x + i, y + h - 1, 0x2500u, &dark);
    /* left edge */
    for (int i = 1; i < h - 1; ++i)
        fossil_fi_canvas_put(c, x, y + i, 0x2502u, &light); /* │ */
    /* right edge */
    for (int i = 1; i < h - 1; ++i)
        fossil_fi_canvas_put(c, x + w - 1, y + i, 0x2502u, &dark);

    /* corners */
    fossil_fi_canvas_put(c, x,         y,         0x250Cu, &light); /* ┌ */
    fossil_fi_canvas_put(c, x + w - 1, y,         0x2510u, &light); /* ┐ */
    fossil_fi_canvas_put(c, x,         y + h - 1, 0x2514u, &dark);  /* └ */
    fossil_fi_canvas_put(c, x + w - 1, y + h - 1, 0x2518u, &dark);  /* ┘ */
}

void fossil_fi_canvas_draw_art(fossil_fi_canvas_t *c, int dest_x, int dest_y,
                               const char *const *art, int rows,
                               const fossil_fi_style_t *style)
{
    if (!c || !c->target || !art || rows <= 0) return;
    for (int r = 0; r < rows; ++r) {
        const char *line = art[r];
        if (!line) continue;
        fossil_fi_canvas_text(c, dest_x, dest_y + r, line, style);
    }
}
