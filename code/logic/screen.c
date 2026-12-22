/**
 * -----------------------------------------------------------------------------
 * Project: Fossil Logic — Fossil Fi
 * screen.c — double-buffered screen surface
 * Licensed under Apache-2.0. Copyright (C) 2013-Current Fossil Logic.
 * -----------------------------------------------------------------------------
 */
#include "fossil/fi/screen.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static fossil_fi_cell_t empty_cell(void)
{
    fossil_fi_cell_t c;
    c.codepoint = (uint32_t)' ';
    fossil_fi_style_reset(&c.style);
    return c;
}

static int cells_equal(const fossil_fi_cell_t *a, const fossil_fi_cell_t *b)
{
    return memcmp(a, b, sizeof(*a)) == 0;
}

/* Encode one Unicode code point as UTF-8.  Invalid and surrogate values
 * are emitted as U+FFFD rather than being allowed to corrupt the terminal. */
static size_t utf8_encode(uint32_t codepoint, char output[4])
{
    if (codepoint == 0 || codepoint > 0x10FFFFu ||
        (codepoint >= 0xD800u && codepoint <= 0xDFFFu))
        codepoint = 0xFFFDu;

    if (codepoint < 0x80u) {
        output[0] = (char)codepoint;
        return 1;
    }
    if (codepoint < 0x800u) {
        output[0] = (char)(0xC0u | (codepoint >> 6));
        output[1] = (char)(0x80u | (codepoint & 0x3Fu));
        return 2;
    }
    if (codepoint < 0x10000u) {
        output[0] = (char)(0xE0u | (codepoint >> 12));
        output[1] = (char)(0x80u | ((codepoint >> 6) & 0x3Fu));
        output[2] = (char)(0x80u | (codepoint & 0x3Fu));
        return 3;
    }

    output[0] = (char)(0xF0u | (codepoint >> 18));
    output[1] = (char)(0x80u | ((codepoint >> 12) & 0x3Fu));
    output[2] = (char)(0x80u | ((codepoint >> 6) & 0x3Fu));
    output[3] = (char)(0x80u | (codepoint & 0x3Fu));
    return 4;
}

static void update_dirty(fossil_fi_screen_t *screen)
{
    if (!screen->front || !screen->back) {
        screen->dirty = screen->back != NULL;
        return;
    }
    size_t cells = (size_t)screen->rows * (size_t)screen->cols;
    screen->dirty = false;
    for (size_t i = 0; i < cells; ++i) {
        if (!cells_equal(&screen->front[i], &screen->back[i])) {
            screen->dirty = true;
            return;
        }
    }
}

static int dimensions_valid(int rows, int cols)
{
    return rows > 0 && cols > 0 &&
           (size_t)rows <= SIZE_MAX / (size_t)cols / sizeof(fossil_fi_cell_t);
}

int32_t fossil_fi_screen_create(fossil_fi_screen_t *screen,
                                fossil_fi_terminal_t *this_term)
{
    if (!screen || !this_term) return -1;
    memset(screen, 0, sizeof(*screen));
    screen->this_term = this_term;
    screen->rows = this_term->rows > 0 ? this_term->rows : 24;
    screen->cols = this_term->cols > 0 ? this_term->cols : 80;

    if (!dimensions_valid(screen->rows, screen->cols)) return -1;

    size_t cells = (size_t)screen->rows * (size_t)screen->cols;
    screen->front = (fossil_fi_cell_t *)calloc(cells, sizeof(fossil_fi_cell_t));
    screen->back  = (fossil_fi_cell_t *)calloc(cells, sizeof(fossil_fi_cell_t));
    if (!screen->front || !screen->back) {
        free(screen->front);
        free(screen->back);
        screen->front = screen->back = NULL;
        return -1;
    }
    fossil_fi_cell_t fill = empty_cell();
    for (size_t i = 0; i < cells; ++i) {
        screen->front[i] = fill;
        screen->back[i]  = fill;
    }
    screen->dirty = true;
    return 0;
}

void fossil_fi_screen_destroy(fossil_fi_screen_t *screen)
{
    if (!screen) return;
    free(screen->front);
    free(screen->back);
    screen->front = screen->back = NULL;
}

int32_t fossil_fi_screen_resize(fossil_fi_screen_t *screen)
{
    if (!screen || !screen->this_term) return -1;
    int new_rows = 0;
    int new_cols = 0;
    int stable_size = 0;
    /* Sample twice so a resize signal cannot leave us with a mixed size. */
    for (int attempt = 0; attempt < 4; ++attempt) {
        fossil_fi_terminal_query_size(screen->this_term);
        int rows = screen->this_term->rows;
        int cols = screen->this_term->cols;
        fossil_fi_terminal_query_size(screen->this_term);
        if (rows == screen->this_term->rows &&
            cols == screen->this_term->cols) {
            new_rows = rows;
            new_cols = cols;
            stable_size = 1;
            break;
        }
    }
    if (!stable_size) return -1;
    if (new_rows == screen->rows && new_cols == screen->cols)
        return 0;
    if (!dimensions_valid(new_rows, new_cols)) return -1;

    size_t cells = (size_t)new_rows * (size_t)new_cols;
    fossil_fi_cell_t *nf = (fossil_fi_cell_t *)calloc(cells, sizeof(fossil_fi_cell_t));
    fossil_fi_cell_t *nb = (fossil_fi_cell_t *)calloc(cells, sizeof(fossil_fi_cell_t));
    if (!nf || !nb) {
        free(nf); free(nb);
        return -1;
    }
    fossil_fi_cell_t fill = empty_cell();
    for (size_t i = 0; i < cells; ++i) {
        nf[i] = fill;
        nb[i] = fill;
    }

    /* Preserve pending drawing across a resize; force every new cell to redraw. */
    if (screen->back && dimensions_valid(screen->rows, screen->cols)) {
        int copy_rows = new_rows < screen->rows ? new_rows : screen->rows;
        int copy_cols = new_cols < screen->cols ? new_cols : screen->cols;
        for (int r = 0; r < copy_rows; ++r)
            memcpy(&nb[(size_t)r * (size_t)new_cols],
                   &screen->back[(size_t)r * (size_t)screen->cols],
                   (size_t)copy_cols * sizeof(*nb));
    }
    /* Invalidate every cell, even when its content equals the old screen. */
    for (size_t i = 0; i < cells; ++i) {
        nf[i] = nb[i];
        nf[i].codepoint = nb[i].codepoint == UINT32_MAX ? 0 : UINT32_MAX;
    }

    free(screen->front);
    free(screen->back);
    screen->front = nf;
    screen->back  = nb;
    screen->rows  = new_rows;
    screen->cols  = new_cols;
    screen->dirty = true;
    return 0;
}

void fossil_fi_screen_clear(fossil_fi_screen_t *screen,
                            const fossil_fi_cell_t *fill)
{
    if (!screen || !screen->back || screen->rows <= 0 || screen->cols <= 0) return;
    fossil_fi_cell_t c = fill ? *fill : empty_cell();
    size_t n = (size_t)screen->rows * (size_t)screen->cols;
    for (size_t i = 0; i < n; ++i)
        screen->back[i] = c;
    update_dirty(screen);
}

void fossil_fi_screen_put(fossil_fi_screen_t *screen,
                          int row, int col,
                          const fossil_fi_cell_t *cell)
{
    if (!screen || !screen->back || !cell) return;
    if (row < 0 || col < 0 || row >= screen->rows || col >= screen->cols)
        return;
    size_t index = (size_t)row * (size_t)screen->cols + (size_t)col;
    screen->back[index] = *cell;
    if (!screen->front) {
        screen->dirty = true;
    } else {
        screen->dirty = !cells_equal(&screen->front[index], &screen->back[index]);
        if (!screen->dirty) update_dirty(screen);
    }
}

void fossil_fi_screen_puts(fossil_fi_screen_t *screen,
                           int row, int col,
                           const char *str,
                           const fossil_fi_style_t *style)
{
    if (!screen || !screen->back || !str || row < 0 || col < 0) return;
    fossil_fi_style_t s;
    if (style) s = *style;
    else fossil_fi_style_reset(&s);

    int c = col;
    const char *p = str;
    while (*p && row < screen->rows) {
        if (*p == '\n') {
            ++row;
            c = col;
            ++p;
            continue;
        }

        /* Decode one UTF-8 scalar; malformed bytes become U+FFFD. */
        uint32_t cp = 0;
        int32_t consumed = fossil_fi_utf8_decode(p, &cp);
        if (consumed <= 0) {
            cp = 0xFFFDu;
            consumed = 1;
        }
        p += consumed;

        /* Skip zero-width / non-printing controls other than TAB. */
        int32_t width = fossil_fi_wcwidth(cp);
        if (cp == (uint32_t)'\t') {
            int next = (c + 8) & ~7;
            if (next > screen->cols) next = screen->cols;
            while (c < next) {
                fossil_fi_cell_t cell;
                cell.codepoint = (uint32_t)' ';
                cell.style = s;
                fossil_fi_screen_put(screen, row, c, &cell);
                ++c;
            }
            continue;
        }
        if (width <= 0) {
            /* Combining marks attach to the previous cell when possible. */
            if (width == 0 && c > col) {
                /* Leave grid as-is; terminal will compose if supported.
                 * Store mark in previous cell by appending is not possible in
                 * a single-codepoint cell model, so drop silently. */
            }
            continue;
        }

        if (c >= screen->cols) break;
        if (c + width > screen->cols) break;

        fossil_fi_cell_t cell;
        cell.codepoint = cp;
        cell.style = s;
        fossil_fi_screen_put(screen, row, c, &cell);

        /* Reserve following columns for wide glyphs so layout stays aligned. */
        for (int w = 1; w < width; ++w) {
            fossil_fi_cell_t cont;
            cont.codepoint = 0; /* width-continuation sentinel */
            cont.style = s;
            fossil_fi_screen_put(screen, row, c + w, &cont);
        }
        c += width;
    }
}

int32_t fossil_fi_screen_refresh(fossil_fi_screen_t *screen)
{
    if (!screen || !screen->this_term || !screen->front || !screen->back)
        return -1;

    if (!screen->dirty) return 0;

    char ansi[64];
    fossil_fi_style_t last;
    fossil_fi_style_reset(&last);
    fossil_fi_terminal_puts(screen->this_term, "\x1b[0m");

    for (int r = 0; r < screen->rows; ++r) {
        int c = 0;
        while (c < screen->cols) {
            size_t index = (size_t)r * (size_t)screen->cols + (size_t)c;
            if (cells_equal(&screen->front[index], &screen->back[index])) {
                ++c;
                continue;
            }
            fossil_fi_terminal_move_cursor(screen->this_term, r + 1, c + 1);
            while (c < screen->cols) {
                index = (size_t)r * (size_t)screen->cols + (size_t)c;
                if (cells_equal(&screen->front[index], &screen->back[index])) break;
                fossil_fi_cell_t *cell = &screen->back[index];
                if (memcmp(&cell->style, &last, sizeof(last)) != 0) {
                    fossil_fi_style_to_ansi(&cell->style, ansi, sizeof(ansi));
                    fossil_fi_terminal_puts(screen->this_term, ansi);
                    last = cell->style;
                }
                /* codepoint 0 is a wide-glyph continuation cell: emit a space
                 * so the cursor advances without a visible double character. */
                if (cell->codepoint == 0) {
                    fossil_fi_terminal_write(screen->this_term, " ", 1);
                } else {
                    char encoded[4];
                    size_t encoded_length = utf8_encode(cell->codepoint, encoded);
                    fossil_fi_terminal_write(screen->this_term, encoded, encoded_length);
                }
                screen->front[index] = *cell;
                ++c;
            }
        }
    }
    fossil_fi_terminal_puts(screen->this_term, "\x1b[0m");
    update_dirty(screen);
    return 0;
}

void fossil_fi_screen_damage(fossil_fi_screen_t *screen,
                             int row, int col, int height, int width)
{
    if (!screen || screen->rows <= 0 || screen->cols <= 0 ||
        height <= 0 || width <= 0)
        return;

    /* Use a wider type so adding dimensions cannot overflow int. */
    int64_t top = row;
    int64_t left = col;
    int64_t bottom = top + (int64_t)height;
    int64_t right = left + (int64_t)width;

    if (top < 0) top = 0;
    if (left < 0) left = 0;
    if (bottom > screen->rows) bottom = screen->rows;
    if (right > screen->cols) right = screen->cols;
    if (top >= bottom || left >= right) return;

    if (!screen->damage.valid) {
        screen->damage.top = (int)top;
        screen->damage.left = (int)left;
        screen->damage.bottom = (int)bottom;
        screen->damage.right = (int)right;
        screen->damage.valid = true;
    } else {
        if (top < screen->damage.top) screen->damage.top = (int)top;
        if (left < screen->damage.left) screen->damage.left = (int)left;
        if (bottom > screen->damage.bottom) screen->damage.bottom = (int)bottom;
        if (right > screen->damage.right) screen->damage.right = (int)right;
    }
    screen->dirty = true;
}

void fossil_fi_screen_set_refresh_interval(fossil_fi_screen_t *screen,
                                           uint32_t interval_ms)
{
    if (!screen) return;
    screen->refresh_interval_ms = interval_ms;
}
