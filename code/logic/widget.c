/**
 * -----------------------------------------------------------------------------
 * Project: Fossil Logic — Fossil Fi (Friendly Interface)
 *
 * High-level widgets (label, button, list, progress, menu, …).
 * These provide the “user-friendly modern curses-like” surface.
 *
 * Licensed under the Apache License, Version 2.0.
 * Author: Michael Gene Brockus (Dreamer)
 * Copyright (C) 2013-Current Fossil Logic. All rights reserved.
 * -----------------------------------------------------------------------------
 */
#include "fossil/fi/widget.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <limits.h>
#include <stdint.h>
#include <errno.h>

void fossil_fi_widget_put_cell(fossil_fi_screen_t *screen,
                               int64_t y, int64_t x,
                               const fossil_fi_cell_t *cell)
{
    if (y < INT_MIN || y > INT_MAX || x < INT_MIN || x > INT_MAX) return;
    /* fossil_fi_screen_put applies the screen's actual row/column bounds. */
    fossil_fi_screen_put(screen, (int)y, (int)x, cell);
}

void fossil_fi_widget_put_char(fossil_fi_screen_t *screen,
                               int y, int64_t x, uint32_t ch,
                               const fossil_fi_style_t *style)
{
    fossil_fi_cell_t cell;
    cell.codepoint = ch;
    cell.style = *style;
    fossil_fi_widget_put_cell(screen, y, x, &cell);
}

typedef struct {
    uint32_t tl, tr, bl, br, h, v;
} fossil_fi_frame_chars_t;

static fossil_fi_frame_chars_t frame_chars_for(fossil_fi_frame_style_t style)
{
    fossil_fi_frame_chars_t c;
    switch (style) {
    case FOSSIL_FI_FRAME_SINGLE:
    case FOSSIL_FI_FRAME_SHADOWED:
    case FOSSIL_FI_FRAME_RAISED:
    case FOSSIL_FI_FRAME_SUNKEN:
        c.tl = 0x250C; c.tr = 0x2510; c.bl = 0x2514; c.br = 0x2518;
        c.h = 0x2500; c.v = 0x2502; break; /* ┌┐└┘─│ */
    case FOSSIL_FI_FRAME_DOUBLE:
        c.tl = 0x2554; c.tr = 0x2557; c.bl = 0x255A; c.br = 0x255D;
        c.h = 0x2550; c.v = 0x2551; break; /* ╔╗╚╝═║ */
    case FOSSIL_FI_FRAME_ROUNDED:
        c.tl = 0x256D; c.tr = 0x256E; c.bl = 0x2570; c.br = 0x256F;
        c.h = 0x2500; c.v = 0x2502; break; /* ╭╮╰╯─│ */
    case FOSSIL_FI_FRAME_HEAVY:
        c.tl = 0x250F; c.tr = 0x2513; c.bl = 0x2517; c.br = 0x251B;
        c.h = 0x2501; c.v = 0x2503; break; /* ┏┓┗┛━┃ */
    case FOSSIL_FI_FRAME_ASCII:
    default:
        c.tl = '+'; c.tr = '+'; c.bl = '+'; c.br = '+';
        c.h = '-'; c.v = '|'; break;
    }
    return c;
}

void fossil_fi_widget_draw_frame_ex(fossil_fi_screen_t *screen,
                                    const fossil_fi_widget_t *w,
                                    const fossil_fi_style_t *style,
                                    fossil_fi_frame_style_t frame_style,
                                    bool shadow)
{
    if (!screen || !w || !style || w->width < 2 || w->height < 2) return;

    fossil_fi_frame_chars_t fc = frame_chars_for(frame_style);
    int64_t right = (int64_t)w->x + w->width - 1;
    int64_t bottom = (int64_t)w->y + w->height - 1;

    /* Bevel styles use two styles: light (top/left) and dark (bottom/right). */
    fossil_fi_style_t light = *style;
    fossil_fi_style_t dark  = *style;
    bool bevel = (frame_style == FOSSIL_FI_FRAME_RAISED ||
                  frame_style == FOSSIL_FI_FRAME_SUNKEN);
    if (bevel) {
        if (frame_style == FOSSIL_FI_FRAME_RAISED) {
            light.attrs |= FOSSIL_FI_ATTR_BOLD;
            dark.attrs  |= FOSSIL_FI_ATTR_DIM;
            dark.attrs  &= ~FOSSIL_FI_ATTR_BOLD;
        } else { /* SUNKEN */
            dark.attrs  |= FOSSIL_FI_ATTR_BOLD;
            light.attrs |= FOSSIL_FI_ATTR_DIM;
            light.attrs &= ~FOSSIL_FI_ATTR_BOLD;
        }
    }

    if (shadow || frame_style == FOSSIL_FI_FRAME_SHADOWED) {
        fossil_fi_style_t dim = *style;
        dim.attrs |= FOSSIL_FI_ATTR_DIM;
        dim.attrs &= ~FOSSIL_FI_ATTR_BOLD;
        /* right shadow column + bottom shadow row using light shade ░ */
        for (int i = 1; i < w->height; ++i)
            fossil_fi_widget_put_char(screen, w->y + i, right + 1, 0x2591u, &dim);
        for (int i = 1; i <= w->width; ++i)
            fossil_fi_widget_put_char(screen, (int)bottom + 1,
                                      (int64_t)w->x + i, 0x2591u, &dim);
    }

    const fossil_fi_style_t *top_style = bevel ? &light : style;
    const fossil_fi_style_t *bot_style = bevel ? &dark  : style;
    const fossil_fi_style_t *left_style  = bevel ? &light : style;
    const fossil_fi_style_t *right_style = bevel ? &dark  : style;

    for (int i = 0; i < w->width; ++i) {
        uint32_t top_ch = (i == 0) ? fc.tl : (i == w->width - 1 ? fc.tr : fc.h);
        uint32_t bot_ch = (i == 0) ? fc.bl : (i == w->width - 1 ? fc.br : fc.h);
        fossil_fi_widget_put_char(screen, w->y, (int64_t)w->x + i, top_ch, top_style);
        if (w->height > 1)
            fossil_fi_widget_put_char(screen, (int)bottom, (int64_t)w->x + i, bot_ch, bot_style);
    }
    for (int i = 1; i < w->height - 1; ++i) {
        fossil_fi_widget_put_char(screen, w->y + i, w->x, fc.v, left_style);
        fossil_fi_widget_put_char(screen, w->y + i, right, fc.v, right_style);
    }
}

void fossil_fi_widget_draw_frame(fossil_fi_screen_t *screen,
                                 const fossil_fi_widget_t *w,
                                 const fossil_fi_style_t *style)
{
    fossil_fi_widget_draw_frame_ex(screen, w, style, FOSSIL_FI_FRAME_ASCII, false);
}

int32_t fossil_fi_widget_label_create(fossil_fi_widget_t *w,
                                      int x, int y, const char *text)
{
    if (!w) return -1;
    memset(w, 0, sizeof(*w));
    w->type = FOSSIL_FI_WIDGET_LABEL;
    w->x = x; w->y = y;
    w->visible = true; w->enabled = true;
    fossil_fi_style_reset(&w->style);
    if (text) {
        size_t text_len = strlen(text);
        if (text_len > INT_MAX) {
            memset(w, 0, sizeof(*w));
            return -1;
        }
        size_t len = text_len + 1;
        w->data.label.text = (char *)malloc(len);
        if (!w->data.label.text) {
            memset(w, 0, sizeof(*w));
            return -1;
        }
        memcpy(w->data.label.text, text, len);
        w->width = (int)text_len;
        w->height = 1;
    }
    return 0;
}

int32_t fossil_fi_widget_button_create(fossil_fi_widget_t *w,
                                       int x, int y, int width,
                                       const char *text)
{
    if (!w || width < 4) return -1;
    memset(w, 0, sizeof(*w));
    w->type = FOSSIL_FI_WIDGET_BUTTON;
    w->x = x; w->y = y; w->width = width; w->height = 1;
    w->visible = true; w->enabled = true;
    fossil_fi_style_reset(&w->style);
    w->style.attrs |= FOSSIL_FI_ATTR_BOLD;
    if (text) {
        size_t len = strlen(text) + 1;
        w->data.button.text = (char *)malloc(len);
        if (!w->data.button.text) {
            memset(w, 0, sizeof(*w));
            return -1;
        }
        memcpy(w->data.button.text, text, len);
    }
    return 0;
}

int32_t fossil_fi_widget_progress_create(fossil_fi_widget_t *w,
                                         int x, int y, int width,
                                         int max)
{
    if (!w || width < 3 || max <= 0) return -1;
    memset(w, 0, sizeof(*w));
    w->type = FOSSIL_FI_WIDGET_PROGRESS;
    w->x = x; w->y = y; w->width = width; w->height = 1;
    w->visible = true; w->enabled = true;
    fossil_fi_style_reset(&w->style);
    w->data.progress.max = max;
    w->data.progress.value = 0;
    return 0;
}

void fossil_fi_widget_destroy(fossil_fi_widget_t *w)
{
    if (!w) return;
    switch (w->type) {
        case FOSSIL_FI_WIDGET_LABEL:
            free(w->data.label.text);
            break;
        case FOSSIL_FI_WIDGET_BUTTON:
            free(w->data.button.text);
            break;
        case FOSSIL_FI_WIDGET_INPUT:
            free(w->data.input.buffer);
            break;
        case FOSSIL_FI_WIDGET_TEXTBOX:
            free(w->data.textbox.buffer);
            break;
        case FOSSIL_FI_WIDGET_CHECKBOX:
            free(w->data.checkbox.text);
            break;
        case FOSSIL_FI_WIDGET_DIALOG:
            free(w->data.dialog.title);
            free(w->data.dialog.message);
            /* custom_labels remain caller-owned */
            break;
        case FOSSIL_FI_WIDGET_STATUSBAR:
            free(w->data.statusbar.text);
            break;
        case FOSSIL_FI_WIDGET_PROMPT:
            free(w->data.prompt.message);
            free(w->data.prompt.buffer);
            break;
        case FOSSIL_FI_WIDGET_CONSOLE: {
            if (w->data.console.lines) {
                for (int i = 0; i < w->data.console.capacity; ++i)
                    free(w->data.console.lines[i]);
                free(w->data.console.lines);
            }
            free(w->data.console.input_buffer);
            break;
        }
        case FOSSIL_FI_WIDGET_NOTIFY:
            free(w->data.notify.title);
            free(w->data.notify.message);
            break;
        case FOSSIL_FI_WIDGET_LIST:
        case FOSSIL_FI_WIDGET_MENU:
        case FOSSIL_FI_WIDGET_TABLE:
        case FOSSIL_FI_WIDGET_RADIO:
        case FOSSIL_FI_WIDGET_TOOLBAR:
        case FOSSIL_FI_WIDGET_TABS:
        case FOSSIL_FI_WIDGET_TREE:
            /* caller owns external arrays / nodes */
            break;
        default:
            break;
    }
    memset(w, 0, sizeof(*w));
}

void fossil_fi_widget_draw(fossil_fi_widget_t *w, fossil_fi_screen_t *screen)
{
    if (!w || !screen || !w->visible) return;

    fossil_fi_style_t style = w->style;
    /* Focus is visible without changing the caller's persistent style. */
    if (w->focused) style.attrs |= FOSSIL_FI_ATTR_BOLD;
    if (!w->enabled) style.attrs &= ~FOSSIL_FI_ATTR_BOLD;

    switch (w->type) {
        case FOSSIL_FI_WIDGET_LABEL:
            if (w->data.label.text)
                fossil_fi_screen_puts(screen, w->y, w->x,
                                      w->data.label.text, &style);
            break;

        case FOSSIL_FI_WIDGET_BUTTON: {
            const char *text = w->data.button.text ? w->data.button.text : "";
            int inner = w->width - 4;
            if (w->width >= 4) {
                fossil_fi_widget_put_char(screen, w->y, w->x,
                                          w->data.button.pressed ? '{' :
                                          (w->focused ? '>' : '['), &style);
                fossil_fi_widget_put_char(screen, w->y, (int64_t)w->x + 1, ' ', &style);
                for (int i = 0; i < inner; ++i) {
                    unsigned char ch = (unsigned char)text[i];
                    fossil_fi_widget_put_char(screen, w->y,
                                              (int64_t)w->x + 2 + i,
                                              ch ? ch : ' ', &style);
                }
                fossil_fi_widget_put_char(screen, w->y,
                                          (int64_t)w->x + w->width - 2, ' ', &style);
                fossil_fi_widget_put_char(screen, w->y,
                                          (int64_t)w->x + w->width - 1,
                                          w->data.button.pressed ? '}' :
                                          (w->focused ? '<' : ']'), &style);
            }
            break;
        }

        case FOSSIL_FI_WIDGET_INPUT: {
            if (w->width <= 0) break;
            fossil_fi_widget_draw_frame(screen, w, &style);
            const char *text = w->data.input.buffer ? w->data.input.buffer : "";
            int left = w->width >= 2 ? 1 : 0;
            int visible = w->width - left - (w->width >= 2 ? 1 : 0);
            if (visible < 0) visible = 0;
            for (int i = 0; i < visible; ++i) {
                unsigned char ch = (unsigned char)text[i];
                fossil_fi_widget_put_char(screen, w->y,
                                          (int64_t)w->x + left + i,
                                          ch ? ch : ' ', &style);
            }
            if (w->focused && visible > 0)
                fossil_fi_widget_put_char(screen, w->y,
                                          (int64_t)w->x + left + visible - 1,
                                          '_', &style);
            break;
        }

        case FOSSIL_FI_WIDGET_TEXTBOX:
            fossil_fi_widget_draw_frame(screen, w, &style);
            if (w->width > 2 && w->height > 2) {
                const char *text = w->data.textbox.buffer ? w->data.textbox.buffer : "";
                int inner_width = w->width - 2;
                int inner_height = w->height - 2;
                int pos = 0;
                for (int row = 0; row < inner_height && text[pos]; ++row) {
                    int line_len = 0;
                    while (text[pos + line_len] && line_len < inner_width) {
                        unsigned char ch = (unsigned char)text[pos + line_len];
                        if (w->data.textbox.word_wrap && ch == '\n') break;
                        fossil_fi_widget_put_char(screen, w->y + 1 + row,
                                                  (int64_t)w->x + 1 + line_len,
                                                  ch ? ch : ' ', &style);
                        ++line_len;
                    }
                    if (text[pos + line_len] == '\n') ++line_len;
                    pos += line_len;
                }
            }
            break;

        case FOSSIL_FI_WIDGET_CHECKBOX: {
            const char *text = w->data.checkbox.text ? w->data.checkbox.text : "";
            fossil_fi_widget_put_char(screen, w->y, w->x, '[', &style);
            fossil_fi_widget_put_char(screen, w->y, (int64_t)w->x + 1,
                                      w->data.checkbox.checked ? 'x' : ' ', &style);
            fossil_fi_widget_put_char(screen, w->y, (int64_t)w->x + 2, ']', &style);
            if (w->width > 3)
                fossil_fi_screen_puts(screen, w->y, w->x + 4, text, &style);
            break;
        }

        case FOSSIL_FI_WIDGET_LIST:
        case FOSSIL_FI_WIDGET_MENU:
            fossil_fi_widget_draw_frame(screen, w, &style);
            if (w->width > 2 && w->height > 2)
                fossil_fi_screen_puts(screen, w->y + 1, w->x + 1,
                                      w->type == FOSSIL_FI_WIDGET_MENU ? "Menu" : "List",
                                      &style);
            break;

        case FOSSIL_FI_WIDGET_PROGRESS: {
            if (w->width < 3 || w->data.progress.max <= 0) break;
            int inner_width = w->width - 2;
            int value = w->data.progress.value;
            if (value < 0) value = 0;
            if (value > w->data.progress.max) value = w->data.progress.max;
            int filled = (int)(((int64_t)value * inner_width) /
                               w->data.progress.max);
            fossil_fi_cell_t cell;
            cell.style = style;
            cell.codepoint = '[';
            fossil_fi_widget_put_cell(screen, w->y, w->x, &cell);
            for (int i = 0; i < inner_width; ++i) {
                cell.codepoint = (uint32_t)(i < filled ? '#' : '-');
                fossil_fi_widget_put_cell(screen, w->y,
                                          (int64_t)w->x + 1 + i, &cell);
            }
            cell.codepoint = ']';
            fossil_fi_widget_put_cell(screen, w->y,
                                      (int64_t)w->x + w->width - 1, &cell);
            break;
        }

        case FOSSIL_FI_WIDGET_SCROLLBAR:
            if (w->data.scrollbar.max > 0 && w->width > 0 && w->height > 0) {
                int extent = w->height > w->width ? w->height : w->width;
                int viewport = w->data.scrollbar.viewport;
                if (viewport < 1) viewport = 1;
                if (viewport > extent) viewport = extent;
                int thumb = (extent * viewport) /
                            (w->data.scrollbar.max + viewport);
                if (thumb < 1) thumb = 1;
                int pos = w->data.scrollbar.max > 0
                        ? (w->data.scrollbar.value * (extent - thumb)) /
                          w->data.scrollbar.max : 0;
                if (w->height > w->width) {
                    for (int i = 0; i < w->height; ++i)
                        fossil_fi_widget_put_char(screen, w->y + i, w->x,
                                                  i >= pos && i < pos + thumb ? '#' : '|', &style);
                } else {
                    for (int i = 0; i < w->width; ++i)
                        fossil_fi_widget_put_char(screen, w->y, (int64_t)w->x + i,
                                                  i >= pos && i < pos + thumb ? '#' : '-', &style);
                }
            }
            break;

        case FOSSIL_FI_WIDGET_DIALOG: {
            fossil_fi_widget_draw_frame_ex(screen, w, &style,
                                          FOSSIL_FI_FRAME_DOUBLE, true);
            if (w->width > 2 && w->height > 2) {
                if (w->data.dialog.title)
                    fossil_fi_screen_puts(screen, w->y + 1, w->x + 1,
                                          w->data.dialog.title, &style);
                if (w->height > 3 && w->data.dialog.message)
                    fossil_fi_screen_puts(screen, w->y + 2, w->x + 1,
                                          w->data.dialog.message, &style);
            }
            /* Button row along the bottom interior line. */
            if (w->height >= 4 && w->width >= 8) {
                const char *presets_ok[] = { "OK" };
                const char *presets_oc[] = { "OK", "Cancel" };
                const char *presets_yn[] = { "Yes", "No" };
                const char *presets_ync[] = { "Yes", "No", "Cancel" };
                const char *const *labels = NULL;
                int count = 0;
                if (w->data.dialog.custom_count > 0 && w->data.dialog.custom_labels) {
                    labels = (const char *const *)w->data.dialog.custom_labels;
                    count = w->data.dialog.custom_count;
                } else {
                    switch (w->data.dialog.buttons) {
                    case FOSSIL_FI_DIALOG_OK:
                        labels = presets_ok; count = 1; break;
                    case FOSSIL_FI_DIALOG_OK_CANCEL:
                        labels = presets_oc; count = 2; break;
                    case FOSSIL_FI_DIALOG_YES_NO:
                        labels = presets_yn; count = 2; break;
                    case FOSSIL_FI_DIALOG_YES_NO_CANCEL:
                    default:
                        labels = presets_ync; count = 3; break;
                    }
                }
                int row = w->y + w->height - 2;
                int pos = w->x + 2;
                for (int i = 0; i < count && pos < w->x + w->width - 2; ++i) {
                    const char *lab = labels[i] ? labels[i] : "";
                    fossil_fi_style_t bs = style;
                    if (i == w->data.dialog.selected)
                        bs.attrs |= FOSSIL_FI_ATTR_REVERSE | FOSSIL_FI_ATTR_BOLD;
                    fossil_fi_widget_put_char(screen, row, pos++, '[', &bs);
                    for (int c = 0; lab[c] && pos < w->x + w->width - 2; ++c)
                        fossil_fi_widget_put_char(screen, row, pos++,
                                                  (unsigned char)lab[c], &bs);
                    if (pos < w->x + w->width - 2)
                        fossil_fi_widget_put_char(screen, row, pos++, ']', &bs);
                    pos += 2; /* gap between buttons */
                }
            }
            break;
        }

        case FOSSIL_FI_WIDGET_PROMPT: {
            fossil_fi_widget_draw_frame_ex(screen, w, &style,
                                          FOSSIL_FI_FRAME_DOUBLE, true);
            if (w->width > 2 && w->height > 2 && w->data.prompt.message)
                fossil_fi_screen_puts(screen, w->y + 1, w->x + 1,
                                      w->data.prompt.message, &style);
            if (w->height >= 4 && w->width > 4) {
                int row = w->y + 2;
                int left = w->x + 1;
                int vis = w->width - 2;
                const char *text = w->data.prompt.buffer ? w->data.prompt.buffer : "";
                for (int i = 0; i < vis; ++i) {
                    unsigned char ch = (unsigned char)text[i];
                    if (w->data.prompt.password && ch)
                        ch = '*';
                    if (!ch) ch = ' ';
                    fossil_fi_widget_put_char(screen, row, (int64_t)left + i, ch, &style);
                }
                if (w->focused && vis > 0) {
                    int cur = w->data.prompt.cursor;
                    if (cur < 0) cur = 0;
                    if (cur >= vis) cur = vis - 1;
                    fossil_fi_widget_put_char(screen, row, (int64_t)left + cur, '_', &style);
                }
            }
            if (w->height >= 5 && w->width >= 10) {
                int row = w->y + w->height - 2;
                const char *labs[2] = { "OK", "Cancel" };
                int pos = w->x + 2;
                for (int i = 0; i < 2; ++i) {
                    fossil_fi_style_t bs = style;
                    if (i == w->data.prompt.selected)
                        bs.attrs |= FOSSIL_FI_ATTR_REVERSE | FOSSIL_FI_ATTR_BOLD;
                    fossil_fi_widget_put_char(screen, row, pos++, '[', &bs);
                    for (int c = 0; labs[i][c]; ++c)
                        fossil_fi_widget_put_char(screen, row, pos++,
                                                  (unsigned char)labs[i][c], &bs);
                    fossil_fi_widget_put_char(screen, row, pos++, ']', &bs);
                    pos += 2;
                }
            }
            break;
        }

        case FOSSIL_FI_WIDGET_TABLE:
            fossil_fi_widget_draw_frame(screen, w, &style);
            if (w->width > 2 && w->height > 2 && w->data.table.column_count > 0) {
                int inner_width = w->width - 2;
                int col_width = inner_width / w->data.table.column_count;
                if (col_width < 1) col_width = 1;
                for (int c = 0; c < w->data.table.column_count; ++c) {
                    int cx = w->x + 1 + c * col_width;
                    if (cx >= w->x + w->width - 1) break;
                    if (w->data.table.headers && w->data.table.headers[c])
                        fossil_fi_screen_puts(screen, w->y + 1, cx,
                                              w->data.table.headers[c], &style);
                }
                int visible_rows = w->height - 3;
                if (visible_rows > w->data.table.row_count)
                    visible_rows = w->data.table.row_count;
                for (int r = 0; r < visible_rows; ++r) {
                    if (!w->data.table.rows || !w->data.table.rows[r]) continue;
                    for (int c = 0; c < w->data.table.column_count; ++c) {
                        int cx = w->x + 1 + c * col_width;
                        if (cx >= w->x + w->width - 1) break;
                        if (w->data.table.rows[r][c])
                            fossil_fi_screen_puts(screen, w->y + 2 + r, cx,
                                                  w->data.table.rows[r][c], &style);
                    }
                }
            }
            break;

        case FOSSIL_FI_WIDGET_RADIO:
            for (int i = 0; i < w->data.radio.count && i < w->height; ++i) {
                fossil_fi_widget_put_char(screen, w->y + i, w->x,
                                          i == w->data.radio.selected ? '(' : '(', &style);
                fossil_fi_widget_put_char(screen, w->y + i, (int64_t)w->x + 1,
                                          i == w->data.radio.selected ? '*' : ' ', &style);
                fossil_fi_widget_put_char(screen, w->y + i, (int64_t)w->x + 2,
                                          ')', &style);
                if (w->data.radio.labels && w->data.radio.labels[i])
                    fossil_fi_screen_puts(screen, w->y + i, w->x + 4,
                                          w->data.radio.labels[i], &style);
            }
            break;

        case FOSSIL_FI_WIDGET_SLIDER: {
            if (w->width < 3 || w->data.slider.max <= w->data.slider.min) break;
            int inner = w->width - 2;
            int value = w->data.slider.value;
            if (value < w->data.slider.min) value = w->data.slider.min;
            if (value > w->data.slider.max) value = w->data.slider.max;
            int pos = (int)(((int64_t)(value - w->data.slider.min) * inner) /
                            (w->data.slider.max - w->data.slider.min));
            fossil_fi_widget_put_char(screen, w->y, w->x, '[', &style);
            for (int i = 0; i < inner; ++i)
                fossil_fi_widget_put_char(screen, w->y, (int64_t)w->x + 1 + i,
                                          i == pos ? 'O' : '-', &style);
            fossil_fi_widget_put_char(screen, w->y,
                                      (int64_t)w->x + w->width - 1, ']', &style);
            break;
        }

        case FOSSIL_FI_WIDGET_STATUSBAR:
            for (int i = 0; i < w->width; ++i)
                fossil_fi_widget_put_char(screen, w->y, (int64_t)w->x + i, ' ', &style);
            if (w->data.statusbar.text)
                fossil_fi_screen_puts(screen, w->y, w->x,
                                      w->data.statusbar.text, &style);
            break;

        case FOSSIL_FI_WIDGET_TOOLBAR:
            if (w->width > 0) {
                int pos = 0;
                for (int i = 0; i < w->data.toolbar.count && pos < w->width; ++i) {
                    fossil_fi_style_t item_style = style;
                    if (i == w->data.toolbar.selected)
                        item_style.attrs |= FOSSIL_FI_ATTR_BOLD;
                    if (pos > 0)
                        fossil_fi_widget_put_char(screen, w->y,
                                                  (int64_t)w->x + pos, '|', &item_style);
                    ++pos;
                    if (w->data.toolbar.items && w->data.toolbar.items[i]) {
                        const char *item = w->data.toolbar.items[i];
                        for (int c = 0; item[c] && pos < w->width; ++c, ++pos)
                            fossil_fi_widget_put_char(screen, w->y,
                                                      (int64_t)w->x + pos,
                                                      (unsigned char)item[c], &item_style);
                    }
                }
            }
            break;

        case FOSSIL_FI_WIDGET_TABS:
            fossil_fi_widget_draw_frame(screen, w, &style);
            if (w->width > 2 && w->data.tabs.count > 0) {
                int pos = w->x + 1;
                for (int i = 0; i < w->data.tabs.count && pos < w->x + w->width - 1; ++i) {
                    if (w->data.tabs.titles && w->data.tabs.titles[i]) {
                        fossil_fi_style_t tab_style = style;
                        if (i == w->data.tabs.selected)
                            tab_style.attrs |= FOSSIL_FI_ATTR_BOLD;
                        for (int c = 0; w->data.tabs.titles[i][c] && pos < w->x + w->width - 1; ++c, ++pos)
                            fossil_fi_widget_put_char(screen, w->y + 1,
                                                      pos,
                                                      (unsigned char)w->data.tabs.titles[i][c],
                                                      &tab_style);
                    }
                    if (pos < w->x + w->width - 1)
                        fossil_fi_widget_put_char(screen, w->y + 1, pos++, '|', &style);
                }
            }
            break;

        case FOSSIL_FI_WIDGET_TREE:
            fossil_fi_widget_draw_frame(screen, w, &style);
            break;

        case FOSSIL_FI_WIDGET_GAUGE:
            if (w->width >= 3) {
                int inner = w->width - 2;
                int filled;
                if (w->data.gauge.indeterminate) {
                    filled = 1;
                } else {
                    int value = w->data.gauge.value;
                    if (value < 0) value = 0;
                    if (w->data.gauge.max > 0 && value > w->data.gauge.max)
                        value = w->data.gauge.max;
                    filled = w->data.gauge.max > 0
                           ? (int)(((int64_t)value * inner) / w->data.gauge.max)
                           : 0;
                }
                fossil_fi_widget_put_char(screen, w->y, w->x, '[', &style);
                for (int i = 0; i < inner; ++i)
                    fossil_fi_widget_put_char(screen, w->y, (int64_t)w->x + 1 + i,
                                              i < filled ? '#' : '-', &style);
                fossil_fi_widget_put_char(screen, w->y,
                                          (int64_t)w->x + w->width - 1, ']', &style);
            }
            break;

        case FOSSIL_FI_WIDGET_SPINNER:
            fossil_fi_widget_put_char(screen, w->y, w->x,
                                      w->focused ? '|' : '.', &style);
            break;

        case FOSSIL_FI_WIDGET_CONSOLE: {
            fossil_fi_widget_draw_frame_ex(screen, w, &style,
                                          FOSSIL_FI_FRAME_SINGLE, false);
            int content_h = w->height - 2;
            int content_w = w->width - 2;
            if (w->data.console.show_input && content_h > 1)
                content_h -= 1; /* reserve bottom row for input */
            if (content_h < 1 || content_w < 1) break;

            int start = 0;
            if (w->data.console.count > content_h) {
                start = w->data.console.count - content_h - w->data.console.scroll_y;
                if (start < 0) start = 0;
                if (start + content_h > w->data.console.count)
                    start = w->data.console.count - content_h;
            }
            for (int row = 0; row < content_h; ++row) {
                int idx = start + row;
                if (idx >= w->data.console.count) break;
                int ring = (w->data.console.head + idx) % w->data.console.capacity;
                const char *line = w->data.console.lines[ring];
                if (!line) continue;
                int len = (int)strlen(line);
                if (len > content_w) len = content_w;
                for (int col = 0; col < len; ++col)
                    fossil_fi_widget_put_char(screen, w->y + 1 + row,
                                              (int64_t)w->x + 1 + col,
                                              (uint32_t)(unsigned char)line[col], &style);
            }
            if (w->data.console.show_input && w->data.console.input_buffer) {
                int iy = w->y + w->height - 2;
                fossil_fi_widget_put_char(screen, iy, w->x + 1, '>', &style);
                int ilen = (int)w->data.console.input_length;
                if (ilen > content_w - 2) ilen = content_w - 2;
                for (int col = 0; col < ilen; ++col)
                    fossil_fi_widget_put_char(screen, iy, (int64_t)w->x + 2 + col,
                                              (uint32_t)(unsigned char)w->data.console.input_buffer[col],
                                              &style);
            }
            break;
        }

        case FOSSIL_FI_WIDGET_NOTIFY: {
            if (!w->data.notify.visible_override &&
                w->data.notify.lifetime_ms > 0.0f &&
                w->data.notify.elapsed_ms >= w->data.notify.lifetime_ms)
                break; /* expired */
            fossil_fi_widget_draw_frame_ex(screen, w, &style,
                                          FOSSIL_FI_FRAME_ROUNDED, true);
            int content_w = w->width - 2;
            int row = w->y + 1;
            if (w->data.notify.title && content_w > 0) {
                fossil_fi_style_t bold = style;
                bold.attrs |= FOSSIL_FI_ATTR_BOLD;
                int len = (int)strlen(w->data.notify.title);
                if (len > content_w) len = content_w;
                for (int col = 0; col < len; ++col)
                    fossil_fi_widget_put_char(screen, row, (int64_t)w->x + 1 + col,
                                              (uint32_t)(unsigned char)w->data.notify.title[col],
                                              &bold);
                row++;
            }
            if (w->data.notify.message && content_w > 0 && row < w->y + w->height - 1) {
                int len = (int)strlen(w->data.notify.message);
                if (len > content_w) len = content_w;
                for (int col = 0; col < len; ++col)
                    fossil_fi_widget_put_char(screen, row, (int64_t)w->x + 1 + col,
                                              (uint32_t)(unsigned char)w->data.notify.message[col],
                                              &style);
            }
            break;
        }

        default:
            break;
    }
}

static int dialog_button_count(const fossil_fi_widget_t *w)
{
    if (!w || w->type != FOSSIL_FI_WIDGET_DIALOG) return 0;
    if (w->data.dialog.custom_count > 0) return w->data.dialog.custom_count;
    switch (w->data.dialog.buttons) {
    case FOSSIL_FI_DIALOG_OK: return 1;
    case FOSSIL_FI_DIALOG_OK_CANCEL:
    case FOSSIL_FI_DIALOG_YES_NO: return 2;
    case FOSSIL_FI_DIALOG_YES_NO_CANCEL: return 3;
    default: return 0;
    }
}

static fossil_fi_dialog_result_t dialog_result_for_index(const fossil_fi_widget_t *w, int idx)
{
    if (!w) return FOSSIL_FI_DIALOG_RESULT_NONE;
    if (w->data.dialog.custom_count > 0) {
        /* Custom options: map first -> OK, last -> CANCEL when possible. */
        if (idx <= 0) return FOSSIL_FI_DIALOG_RESULT_OK;
        if (idx == w->data.dialog.custom_count - 1 && w->data.dialog.custom_count > 1)
            return FOSSIL_FI_DIALOG_RESULT_CANCEL;
        return FOSSIL_FI_DIALOG_RESULT_OK;
    }
    switch (w->data.dialog.buttons) {
    case FOSSIL_FI_DIALOG_OK:
        return FOSSIL_FI_DIALOG_RESULT_OK;
    case FOSSIL_FI_DIALOG_OK_CANCEL:
        return idx == 0 ? FOSSIL_FI_DIALOG_RESULT_OK : FOSSIL_FI_DIALOG_RESULT_CANCEL;
    case FOSSIL_FI_DIALOG_YES_NO:
        return idx == 0 ? FOSSIL_FI_DIALOG_RESULT_YES : FOSSIL_FI_DIALOG_RESULT_NO;
    case FOSSIL_FI_DIALOG_YES_NO_CANCEL:
        if (idx == 0) return FOSSIL_FI_DIALOG_RESULT_YES;
        if (idx == 1) return FOSSIL_FI_DIALOG_RESULT_NO;
        return FOSSIL_FI_DIALOG_RESULT_CANCEL;
    default:
        return FOSSIL_FI_DIALOG_RESULT_NONE;
    }
}

bool fossil_fi_widget_handle_event(fossil_fi_widget_t *w,
                                   const fossil_fi_event_t *ev)
{
    if (!w || !ev || !w->enabled || !w->visible) return false;
    if (ev->type != FOSSIL_FI_EVENT_KEY) return false;

    fossil_fi_key_t key = ev->data.key.key;

    if (w->type == FOSSIL_FI_WIDGET_BUTTON && w->focused) {
        w->data.button.pressed = (key == FOSSIL_FI_KEY_ENTER);
        return w->data.button.pressed;
    }

    if (w->type == FOSSIL_FI_WIDGET_DIALOG && w->focused) {
        int count = dialog_button_count(w);
        if (count <= 0) return false;
        if (key == FOSSIL_FI_KEY_LEFT || key == FOSSIL_FI_KEY_TAB) {
            w->data.dialog.selected = (w->data.dialog.selected - 1 + count) % count;
            return true;
        }
        if (key == FOSSIL_FI_KEY_RIGHT) {
            w->data.dialog.selected = (w->data.dialog.selected + 1) % count;
            return true;
        }
        if (key == FOSSIL_FI_KEY_ENTER) {
            w->data.dialog.result = dialog_result_for_index(w, w->data.dialog.selected);
            return true;
        }
        if (key == FOSSIL_FI_KEY_ESC) {
            w->data.dialog.result = FOSSIL_FI_DIALOG_RESULT_CANCEL;
            return true;
        }
        return false;
    }

    if (w->type == FOSSIL_FI_WIDGET_PROMPT && w->focused) {
        if (key == FOSSIL_FI_KEY_LEFT || key == FOSSIL_FI_KEY_RIGHT || key == FOSSIL_FI_KEY_TAB) {
            w->data.prompt.selected ^= 1;
            return true;
        }
        if (key == FOSSIL_FI_KEY_ENTER) {
            w->data.prompt.result = (w->data.prompt.selected == 0)
                ? FOSSIL_FI_DIALOG_RESULT_OK
                : FOSSIL_FI_DIALOG_RESULT_CANCEL;
            return true;
        }
        if (key == FOSSIL_FI_KEY_ESC) {
            w->data.prompt.result = FOSSIL_FI_DIALOG_RESULT_CANCEL;
            return true;
        }
        if (key == FOSSIL_FI_KEY_BACKSPACE) {
            if (w->data.prompt.length > 0 && w->data.prompt.buffer) {
                w->data.prompt.buffer[--w->data.prompt.length] = '\0';
                if (w->data.prompt.cursor > (int)w->data.prompt.length)
                    w->data.prompt.cursor = (int)w->data.prompt.length;
            }
            return true;
        }
        if (key == FOSSIL_FI_KEY_CHAR && ev->data.key.codepoint >= 32 &&
            ev->data.key.codepoint < 127 && w->data.prompt.buffer) {
            if (w->data.prompt.length + 1 < w->data.prompt.capacity) {
                w->data.prompt.buffer[w->data.prompt.length++] =
                    (char)ev->data.key.codepoint;
                w->data.prompt.buffer[w->data.prompt.length] = '\0';
                w->data.prompt.cursor = (int)w->data.prompt.length;
            }
            return true;
        }
        return false;
    }

    if (w->type == FOSSIL_FI_WIDGET_RADIO && w->focused) {
        if (key == FOSSIL_FI_KEY_UP && w->data.radio.selected > 0) {
            --w->data.radio.selected;
            return true;
        }
        if (key == FOSSIL_FI_KEY_DOWN &&
            w->data.radio.selected + 1 < w->data.radio.count) {
            ++w->data.radio.selected;
            return true;
        }
        return false;
    }

    if (w->type == FOSSIL_FI_WIDGET_SLIDER && w->focused) {
        int step = w->data.slider.step > 0 ? w->data.slider.step : 1;
        if (key == FOSSIL_FI_KEY_LEFT || key == FOSSIL_FI_KEY_DOWN) {
            w->data.slider.value -= step;
            if (w->data.slider.value < w->data.slider.min)
                w->data.slider.value = w->data.slider.min;
            return true;
        }
        if (key == FOSSIL_FI_KEY_RIGHT || key == FOSSIL_FI_KEY_UP) {
            w->data.slider.value += step;
            if (w->data.slider.value > w->data.slider.max)
                w->data.slider.value = w->data.slider.max;
            return true;
        }
        return false;
    }

    return false;
}

/*
 * Deprecated fossil-io compatibility entry points.
 *
 * These signatures do not accept a screen/canvas, so they cannot participate
 * in a caller's retained-mode widget tree. New code should create and draw
 * widgets against its fossil_fi_screen_t instead. Keep these terminal
 * adapters only for source compatibility until downstream callers migrate.
 */
int fossil_fi_widget_display_menu(const char *prompt,
                                  const char *choices[],
                                  int num_choices)
{
    if (!choices || num_choices <= 0) return -1;
    if (prompt) fprintf(stdout, "\033[2J\033[H%s\n\n", prompt);
    else fputs("\033[2J\033[H", stdout);

    /* Render a simple terminal menu; the highlighted row is the default. */
    for (int i = 0; i < num_choices; ++i) {
        if (i == 0) fputs("\033[7m", stdout);
        fprintf(stdout, "  %d) %s", i + 1, choices[i] ? choices[i] : "");
        if (i == 0) fputs("\033[0m", stdout);
        fputc('\n', stdout);
    }
    fputs("\nSelect an item by number: ", stdout);
    fflush(stdout);

    char input[64];
    if (!fgets(input, sizeof(input), stdin)) return -1;
    errno = 0;
    char *end = NULL;
    long selection = strtol(input, &end, 10);
    while (end && (*end == ' ' || *end == '\t' || *end == '\r' || *end == '\n'))
        ++end;
    if (errno == ERANGE || end == input || !end || *end != '\0' ||
        selection < 1 || selection > num_choices)
        return -1;
    return (int)selection - 1;
}

void fossil_fi_widget_show_progress(int progress)
{
    if (progress < 0) progress = 0;
    if (progress > 100) progress = 100;
    int bars = progress / 2;
    fputs("\r\033[2K[", stdout);
    for (int i = 0; i < 50; ++i)
        fputc(i < bars ? '#' : '-', stdout);
    fprintf(stdout, "] %3d%%", progress);
    fflush(stdout);
    if (progress >= 100) fputc('\n', stdout);
}

int32_t fossil_fi_widget_textbox_create(fossil_fi_widget_t *w,
                                        int x, int y, int width, int height,
                                        const char *text, bool word_wrap)
{
    if (!w || width <= 0 || height <= 0) return -1;
    memset(w, 0, sizeof(*w));
    w->type = FOSSIL_FI_WIDGET_TEXTBOX;
    w->x = x; w->y = y; w->width = width; w->height = height;
    w->visible = true; w->enabled = true;
    fossil_fi_style_reset(&w->style);
    w->data.textbox.word_wrap = word_wrap;
    if (text) {
        size_t len = strlen(text) + 1;
        w->data.textbox.buffer = (char *)malloc(len);
        if (!w->data.textbox.buffer) return -1;
        memcpy(w->data.textbox.buffer, text, len);
    }
    return 0;
}

int32_t fossil_fi_widget_scrollbar_create(fossil_fi_widget_t *w,
                                          int x, int y, int width, int height,
                                          fossil_fi_scrollbar_orientation_t orientation,
                                          int max, int viewport)
{
    if (!w || width <= 0 || height <= 0 || max < 0 || viewport < 0) return -1;
    memset(w, 0, sizeof(*w));
    w->type = FOSSIL_FI_WIDGET_SCROLLBAR;
    w->x = x; w->y = y; w->width = width; w->height = height;
    w->visible = true; w->enabled = true;
    fossil_fi_style_reset(&w->style);
    w->data.scrollbar.orientation = orientation;
    w->data.scrollbar.max = max;
    w->data.scrollbar.viewport = viewport;
    w->data.scrollbar.value = 0;
    return 0;
}

int32_t fossil_fi_widget_dialog_create(fossil_fi_widget_t *w,
                                       int x, int y, int width, int height,
                                       const char *title, const char *message,
                                       fossil_fi_dialog_buttons_t buttons,
                                       bool modal)
{
    if (!w || width < 3 || height < 3) return -1;
    memset(w, 0, sizeof(*w));
    w->type = FOSSIL_FI_WIDGET_DIALOG;
    w->x = x; w->y = y; w->width = width; w->height = height;
    w->visible = true; w->enabled = true;
    fossil_fi_style_reset(&w->style);
    w->data.dialog.buttons = buttons;
    w->data.dialog.modal = modal;
    w->data.dialog.result = FOSSIL_FI_DIALOG_RESULT_NONE;
    w->data.dialog.selected = 0;
    w->data.dialog.custom_labels = NULL;
    w->data.dialog.custom_count = 0;
    if (title) {
        size_t len = strlen(title) + 1;
        w->data.dialog.title = (char *)malloc(len);
        if (!w->data.dialog.title) return -1;
        memcpy(w->data.dialog.title, title, len);
    }
    if (message) {
        size_t len = strlen(message) + 1;
        w->data.dialog.message = (char *)malloc(len);
        if (!w->data.dialog.message) {
            free(w->data.dialog.title);
            w->data.dialog.title = NULL;
            return -1;
        }
        memcpy(w->data.dialog.message, message, len);
    }
    return 0;
}

int32_t fossil_fi_widget_table_create(fossil_fi_widget_t *w,
                                      int x, int y, int width, int height,
                                      char **headers, char ***rows,
                                      int column_count, int row_count)
{
    if (!w || width <= 0 || height <= 0 || column_count < 0 || row_count < 0) return -1;
    memset(w, 0, sizeof(*w));
    w->type = FOSSIL_FI_WIDGET_TABLE;
    w->x = x; w->y = y; w->width = width; w->height = height;
    w->visible = true; w->enabled = true;
    fossil_fi_style_reset(&w->style);
    w->data.table.headers = headers;
    w->data.table.rows = rows;
    w->data.table.column_count = column_count;
    w->data.table.row_count = row_count;
    return 0;
}

int32_t fossil_fi_widget_radio_create(fossil_fi_widget_t *w,
                                      int x, int y,
                                      char **labels, int count, int selected)
{
    if (!w || count < 0) return -1;
    memset(w, 0, sizeof(*w));
    w->type = FOSSIL_FI_WIDGET_RADIO;
    w->x = x; w->y = y; w->width = 1; w->height = count;
    w->visible = true; w->enabled = true;
    fossil_fi_style_reset(&w->style);
    w->data.radio.labels = labels;
    w->data.radio.count = count;
    w->data.radio.selected = selected >= 0 && selected < count ? selected : 0;
    return 0;
}

int32_t fossil_fi_widget_slider_create(fossil_fi_widget_t *w,
                                       int x, int y, int width,
                                       int min, int max, int value, int step,
                                       bool mouse_enabled)
{
    if (!w || width < 3 || max <= min || step <= 0) return -1;
    memset(w, 0, sizeof(*w));
    w->type = FOSSIL_FI_WIDGET_SLIDER;
    w->x = x; w->y = y; w->width = width; w->height = 1;
    w->visible = true; w->enabled = true;
    fossil_fi_style_reset(&w->style);
    w->data.slider.min = min;
    w->data.slider.max = max;
    w->data.slider.value = value < min ? min : (value > max ? max : value);
    w->data.slider.step = step;
    w->data.slider.mouse_enabled = mouse_enabled;
    return 0;
}

int32_t fossil_fi_widget_statusbar_create(fossil_fi_widget_t *w,
                                          int x, int y, int width,
                                          const char *text)
{
    if (!w || width <= 0) return -1;
    memset(w, 0, sizeof(*w));
    w->type = FOSSIL_FI_WIDGET_STATUSBAR;
    w->x = x; w->y = y; w->width = width; w->height = 1;
    w->visible = true; w->enabled = true;
    fossil_fi_style_reset(&w->style);
    if (text) {
        size_t len = strlen(text) + 1;
        w->data.statusbar.text = (char *)malloc(len);
        if (!w->data.statusbar.text) return -1;
        memcpy(w->data.statusbar.text, text, len);
    }
    return 0;
}

int32_t fossil_fi_widget_toolbar_create(fossil_fi_widget_t *w,
                                        int x, int y, int width,
                                        char **items, int count, int selected)
{
    if (!w || width <= 0 || count < 0) return -1;
    memset(w, 0, sizeof(*w));
    w->type = FOSSIL_FI_WIDGET_TOOLBAR;
    w->x = x; w->y = y; w->width = width; w->height = 1;
    w->visible = true; w->enabled = true;
    fossil_fi_style_reset(&w->style);
    w->data.toolbar.items = items;
    w->data.toolbar.count = count;
    w->data.toolbar.selected = selected >= 0 && selected < count ? selected : 0;
    return 0;
}

int32_t fossil_fi_widget_tabs_create(fossil_fi_widget_t *w,
                                     int x, int y, int width, int height,
                                     char **titles, int count, int selected)
{
    if (!w || width <= 0 || height <= 0 || count < 0) return -1;
    memset(w, 0, sizeof(*w));
    w->type = FOSSIL_FI_WIDGET_TABS;
    w->x = x; w->y = y; w->width = width; w->height = height;
    w->visible = true; w->enabled = true;
    fossil_fi_style_reset(&w->style);
    w->data.tabs.titles = titles;
    w->data.tabs.count = count;
    w->data.tabs.selected = selected >= 0 && selected < count ? selected : 0;
    return 0;
}

int32_t fossil_fi_widget_tree_create(fossil_fi_widget_t *w,
                                     int x, int y, int width, int height,
                                     fossil_fi_tree_node_t *root)
{
    if (!w || width <= 0 || height <= 0) return -1;
    memset(w, 0, sizeof(*w));
    w->type = FOSSIL_FI_WIDGET_TREE;
    w->x = x; w->y = y; w->width = width; w->height = height;
    w->visible = true; w->enabled = true;
    fossil_fi_style_reset(&w->style);
    w->data.tree.root = root;
    return 0;
}

int32_t fossil_fi_widget_gauge_create(fossil_fi_widget_t *w,
                                      int x, int y, int width,
                                      int max, bool indeterminate)
{
    if (!w || width < 3 || (!indeterminate && max <= 0)) return -1;
    memset(w, 0, sizeof(*w));
    w->type = FOSSIL_FI_WIDGET_GAUGE;
    w->x = x; w->y = y; w->width = width; w->height = 1;
    w->visible = true; w->enabled = true;
    fossil_fi_style_reset(&w->style);
    w->data.gauge.max = max;
    w->data.gauge.value = 0;
    w->data.gauge.indeterminate = indeterminate;
    return 0;
}

int32_t fossil_fi_widget_spinner_create(fossil_fi_widget_t *w,
                                        int x, int y)
{
    if (!w) return -1;
    memset(w, 0, sizeof(*w));
    w->type = FOSSIL_FI_WIDGET_SPINNER;
    w->x = x; w->y = y; w->width = 1; w->height = 1;
    w->visible = true; w->enabled = true;
    fossil_fi_style_reset(&w->style);
    return 0;
}


int32_t fossil_fi_widget_dialog_set_options(fossil_fi_widget_t *w,
                                            char **labels, int count)
{
    if (!w || w->type != FOSSIL_FI_WIDGET_DIALOG) return -1;
    if (!labels || count < 1) {
        w->data.dialog.custom_labels = NULL;
        w->data.dialog.custom_count = 0;
        w->data.dialog.selected = 0;
        return 0;
    }
    w->data.dialog.custom_labels = labels;
    w->data.dialog.custom_count = count;
    if (w->data.dialog.selected >= count)
        w->data.dialog.selected = 0;
    return 0;
}

int32_t fossil_fi_widget_prompt_create(fossil_fi_widget_t *w,
                                       int x, int y, int width, int height,
                                       const char *message,
                                       const char *default_text,
                                       bool password)
{
    if (!w || width < 10 || height < 5) return -1;
    memset(w, 0, sizeof(*w));
    w->type = FOSSIL_FI_WIDGET_PROMPT;
    w->x = x; w->y = y; w->width = width; w->height = height;
    w->visible = true; w->enabled = true; w->focused = true;
    fossil_fi_style_reset(&w->style);
    w->data.prompt.password = password;
    w->data.prompt.result = FOSSIL_FI_DIALOG_RESULT_NONE;
    w->data.prompt.selected = 0;
    w->data.prompt.capacity = 256;
    w->data.prompt.buffer = (char *)calloc(w->data.prompt.capacity, 1);
    if (!w->data.prompt.buffer) {
        memset(w, 0, sizeof(*w));
        return -1;
    }
    if (default_text) {
        size_t len = strlen(default_text);
        if (len >= w->data.prompt.capacity)
            len = w->data.prompt.capacity - 1;
        memcpy(w->data.prompt.buffer, default_text, len);
        w->data.prompt.buffer[len] = '\0';
        w->data.prompt.length = len;
        w->data.prompt.cursor = (int)len;
    }
    if (message) {
        size_t len = strlen(message) + 1;
        w->data.prompt.message = (char *)malloc(len);
        if (!w->data.prompt.message) {
            free(w->data.prompt.buffer);
            memset(w, 0, sizeof(*w));
            return -1;
        }
        memcpy(w->data.prompt.message, message, len);
    }
    return 0;
}

int32_t fossil_fi_widget_console_create(fossil_fi_widget_t *w,
                                        int x, int y, int width, int height,
                                        int line_capacity, bool show_input)
{
    if (!w || width < 6 || height < 3 || line_capacity < 1) return -1;
    memset(w, 0, sizeof(*w));
    w->type = FOSSIL_FI_WIDGET_CONSOLE;
    w->x = x; w->y = y; w->width = width; w->height = height;
    w->visible = true; w->enabled = true;
    fossil_fi_style_reset(&w->style);

    w->data.console.capacity = line_capacity;
    w->data.console.lines = (char **)calloc((size_t)line_capacity, sizeof(char *));
    if (!w->data.console.lines) {
        memset(w, 0, sizeof(*w));
        return -1;
    }
    w->data.console.count = 0;
    w->data.console.head = 0;
    w->data.console.scroll_y = 0;
    w->data.console.auto_scroll = true;
    w->data.console.show_input = show_input;

    if (show_input) {
        w->data.console.input_capacity = 256;
        w->data.console.input_buffer = (char *)calloc(w->data.console.input_capacity, 1);
        if (!w->data.console.input_buffer) {
            free(w->data.console.lines);
            memset(w, 0, sizeof(*w));
            return -1;
        }
    }
    return 0;
}

int32_t fossil_fi_widget_console_append(fossil_fi_widget_t *w, const char *text)
{
    if (!w || w->type != FOSSIL_FI_WIDGET_CONSOLE || !w->data.console.lines)
        return -1;

    char *copy = NULL;
    if (text) {
        size_t len = strlen(text) + 1;
        copy = (char *)malloc(len);
        if (!copy) return -1;
        memcpy(copy, text, len);
    } else {
        copy = (char *)calloc(1, 1);
        if (!copy) return -1;
    }

    int slot;
    if (w->data.console.count < w->data.console.capacity) {
        slot = (w->data.console.head + w->data.console.count) % w->data.console.capacity;
        w->data.console.count++;
    } else {
        /* overwrite oldest */
        slot = w->data.console.head;
        free(w->data.console.lines[slot]);
        w->data.console.head = (w->data.console.head + 1) % w->data.console.capacity;
    }
    w->data.console.lines[slot] = copy;

    if (w->data.console.auto_scroll)
        w->data.console.scroll_y = 0;
    return 0;
}

int32_t fossil_fi_widget_notify_create(fossil_fi_widget_t *w,
                                       int x, int y, int width,
                                       const char *title, const char *message,
                                       float lifetime_ms, bool dismissible)
{
    if (!w || width < 8) return -1;
    memset(w, 0, sizeof(*w));
    w->type = FOSSIL_FI_WIDGET_NOTIFY;
    w->x = x; w->y = y; w->width = width;
    w->height = (title && message) ? 4 : 3;
    w->visible = true; w->enabled = true;
    fossil_fi_style_reset(&w->style);

    w->data.notify.lifetime_ms = lifetime_ms > 0.0f ? lifetime_ms : 0.0f;
    w->data.notify.elapsed_ms = 0.0f;
    w->data.notify.priority = 0;
    w->data.notify.dismissible = dismissible;
    w->data.notify.visible_override = true;

    if (title) {
        size_t len = strlen(title) + 1;
        w->data.notify.title = (char *)malloc(len);
        if (!w->data.notify.title) {
            memset(w, 0, sizeof(*w));
            return -1;
        }
        memcpy(w->data.notify.title, title, len);
    }
    if (message) {
        size_t len = strlen(message) + 1;
        w->data.notify.message = (char *)malloc(len);
        if (!w->data.notify.message) {
            free(w->data.notify.title);
            memset(w, 0, sizeof(*w));
            return -1;
        }
        memcpy(w->data.notify.message, message, len);
    }
    return 0;
}

bool fossil_fi_widget_notify_update(fossil_fi_widget_t *w, float dt_ms)
{
    if (!w || w->type != FOSSIL_FI_WIDGET_NOTIFY) return false;
    if (!w->data.notify.visible_override) return false;
    if (w->data.notify.lifetime_ms <= 0.0f) return true; /* sticky */

    if (dt_ms < 0.0f) dt_ms = 0.0f;
    w->data.notify.elapsed_ms += dt_ms;
    if (w->data.notify.elapsed_ms >= w->data.notify.lifetime_ms) {
        w->data.notify.visible_override = false;
        w->visible = false;
        return false;
    }
    return true;
}
