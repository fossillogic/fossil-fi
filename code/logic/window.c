/**
 * -----------------------------------------------------------------------------
 * Project: Fossil Logic — Fossil Fi
 * window.c — basic window / panel implementation
 * Licensed under Apache-2.0. Copyright (C) 2013-Current Fossil Logic.
 * -----------------------------------------------------------------------------
 */
#include "fossil/fi/window.h"
#include <stdlib.h>
#include <string.h>

typedef struct fossil_fi_window_node {
    fossil_fi_window_t *window;
    struct fossil_fi_window_node *next;
} fossil_fi_window_node_t;

static fossil_fi_window_node_t *fossil_fi_windows;
static fossil_fi_window_t *fossil_fi_focused_window;
static fossil_fi_window_t *fossil_fi_modal_window;
static int32_t fossil_fi_next_z;

static void fossil_fi_window_register(fossil_fi_window_t *win)
{
    fossil_fi_window_node_t *node =
        (fossil_fi_window_node_t *)malloc(sizeof(*node));
    if (!node) return;
    node->window = win;
    node->next = fossil_fi_windows;
    fossil_fi_windows = node;
    win->z = fossil_fi_next_z++;
}

static void fossil_fi_window_unregister(fossil_fi_window_t *win)
{
    fossil_fi_window_node_t **link = &fossil_fi_windows;
    while (*link) {
        fossil_fi_window_node_t *node = *link;
        if (node->window == win) {
            *link = node->next;
            free(node);
            break;
        }
        link = &node->next;
    }
    if (fossil_fi_focused_window == win) fossil_fi_focused_window = NULL;
    if (fossil_fi_modal_window == win) fossil_fi_modal_window = NULL;
}

static void fossil_fi_window_put(fossil_fi_screen_t *screen, int y, int x,
                                 const fossil_fi_cell_t *cell)
{
    if (!screen || !cell || y < 0 || x < 0 || y >= screen->rows ||
        x >= screen->cols) return;
    fossil_fi_screen_put(screen, y, x, cell);
}

int32_t fossil_fi_window_create(fossil_fi_window_t *win,
                                int x, int y, int width, int height,
                                const char *title, bool border)
{
    if (!win || width < 3 || height < 3) return -1;
    memset(win, 0, sizeof(*win));
    win->x = x;
    win->y = y;
    win->width = width;
    win->height = height;
    win->border = border;
    win->visible = true;
    win->z = 0;
    fossil_fi_style_reset(&win->border_style);
    fossil_fi_style_reset(&win->title_style);
    win->title_style.attrs |= FOSSIL_FI_ATTR_BOLD;

    if (title) {
        size_t len = strlen(title) + 1;
        win->title = (char *)malloc(len);
        if (win->title) memcpy(win->title, title, len);
    }

    /* Content area is the inner region when bordered */
    int cw = border ? width - 2 : width;
    int ch = border ? height - 2 : height;
    if (cw < 1) cw = 1;
    if (ch < 1) ch = 1;

    win->content = (fossil_fi_screen_t *)calloc(1, sizeof(fossil_fi_screen_t));
    if (!win->content) {
        free(win->title);
        return -1;
    }
    win->content->rows = ch;
    win->content->cols = cw;
    size_t cells = (size_t)cw * (size_t)ch;
    win->content->front = (fossil_fi_cell_t *)calloc(cells, sizeof(fossil_fi_cell_t));
    win->content->back  = (fossil_fi_cell_t *)calloc(cells, sizeof(fossil_fi_cell_t));
    if (!win->content->front || !win->content->back) {
        free(win->content->front);
        free(win->content->back);
        free(win->content);
        free(win->title);
        return -1;
    }
    fossil_fi_window_register(win);
    return 0;
}

void fossil_fi_window_destroy(fossil_fi_window_t *win)
{
    if (!win) return;
    fossil_fi_window_unregister(win);
    free(win->title);
    if (win->content) {
        free(win->content->front);
        free(win->content->back);
        free(win->content);
    }
    memset(win, 0, sizeof(*win));
}

void fossil_fi_window_move(fossil_fi_window_t *win, int x, int y)
{
    if (!win) return;
    win->x = x;
    win->y = y;
}

void fossil_fi_window_resize(fossil_fi_window_t *win, int width, int height)
{
    if (!win || width < 3 || height < 3) return;
    int cw = win->border ? width - 2 : width;
    int ch = win->border ? height - 2 : height;
    size_t cells = (size_t)cw * (size_t)ch;
    fossil_fi_cell_t *front = (fossil_fi_cell_t *)calloc(cells, sizeof(*front));
    fossil_fi_cell_t *back = (fossil_fi_cell_t *)calloc(cells, sizeof(*back));
    if (!front || !back) {
        free(front);
        free(back);
        return;
    }
    if (win->content) {
        int copy_rows = win->content->rows < ch ? win->content->rows : ch;
        int copy_cols = win->content->cols < cw ? win->content->cols : cw;
        for (int r = 0; r < copy_rows; ++r) {
            memcpy(front + (size_t)r * cw,
                   win->content->front + (size_t)r * win->content->cols,
                   (size_t)copy_cols * sizeof(*front));
            memcpy(back + (size_t)r * cw,
                   win->content->back + (size_t)r * win->content->cols,
                   (size_t)copy_cols * sizeof(*back));
        }
        free(win->content->front);
        free(win->content->back);
        win->content->front = front;
        win->content->back = back;
        win->content->rows = ch;
        win->content->cols = cw;
    }
    win->width = width;
    win->height = height;
}

void fossil_fi_window_show(fossil_fi_window_t *win)
{
    if (win) win->visible = true;
}

void fossil_fi_window_hide(fossil_fi_window_t *win)
{
    if (!win) return;
    win->visible = false;
    if (fossil_fi_focused_window == win) fossil_fi_focused_window = NULL;
    if (fossil_fi_modal_window == win) fossil_fi_modal_window = NULL;
}

void fossil_fi_window_focus(fossil_fi_window_t *win)
{
    if (win && win->visible &&
        (!fossil_fi_modal_window || fossil_fi_modal_window == win))
        fossil_fi_focused_window = win;
}

fossil_fi_window_t *fossil_fi_window_focused(void)
{
    return fossil_fi_focused_window;
}

void fossil_fi_window_focus_next(void)
{
    fossil_fi_window_node_t *start = NULL;
    if (fossil_fi_focused_window) {
        for (fossil_fi_window_node_t *n = fossil_fi_windows; n; n = n->next) {
            if (n->window == fossil_fi_focused_window) {
                start = n->next ? n->next : fossil_fi_windows;
                break;
            }
        }
    }
    if (!start) start = fossil_fi_windows;
    fossil_fi_window_node_t *n = start;
    while (n) {
        fossil_fi_window_t *candidate = n->window;
        if (candidate->visible &&
            (!fossil_fi_modal_window || fossil_fi_modal_window == candidate)) {
            fossil_fi_focused_window = candidate;
            return;
        }
        n = n->next;
    }
    for (n = fossil_fi_windows; n && n != start; n = n->next) {
        fossil_fi_window_t *candidate = n->window;
        if (candidate->visible &&
            (!fossil_fi_modal_window || fossil_fi_modal_window == candidate)) {
            fossil_fi_focused_window = candidate;
            return;
        }
    }
}

void fossil_fi_window_set_modal(fossil_fi_window_t *win, bool modal)
{
    if (modal) {
        if (win && win->visible) {
            fossil_fi_modal_window = win;
            fossil_fi_focused_window = win;
        }
    } else if (!win || fossil_fi_modal_window == win) {
        fossil_fi_modal_window = NULL;
    }
}

void fossil_fi_window_set_z(fossil_fi_window_t *win, int32_t z)
{
    if (win) win->z = z;
}

void fossil_fi_window_draw(fossil_fi_window_t *win, fossil_fi_screen_t *screen)
{
    if (!win || !screen || !win->visible) return;
    if (fossil_fi_modal_window && fossil_fi_modal_window != win) return;

    /* Simple box-drawing characters */
    const uint32_t tl = 0x250C, tr = 0x2510, bl = 0x2514, br = 0x2518;
    const uint32_t h  = 0x2500, v  = 0x2502;

    fossil_fi_cell_t cell;
    fossil_fi_style_reset(&cell.style);
    cell.style = win->border_style;

    if (win->border) {
        /* top / bottom */
        for (int i = 0; i < win->width; ++i) {
            cell.codepoint = h;
            fossil_fi_window_put(screen, win->y, win->x + i, &cell);
            fossil_fi_window_put(screen, win->y + win->height - 1, win->x + i, &cell);
        }
        /* sides */
        for (int i = 0; i < win->height; ++i) {
            cell.codepoint = v;
            fossil_fi_window_put(screen, win->y + i, win->x, &cell);
            fossil_fi_window_put(screen, win->y + i, win->x + win->width - 1, &cell);
        }
        /* corners */
        cell.codepoint = tl; fossil_fi_window_put(screen, win->y, win->x, &cell);
        cell.codepoint = tr; fossil_fi_window_put(screen, win->y, win->x + win->width - 1, &cell);
        cell.codepoint = bl; fossil_fi_window_put(screen, win->y + win->height - 1, win->x, &cell);
        cell.codepoint = br; fossil_fi_window_put(screen, win->y + win->height - 1, win->x + win->width - 1, &cell);

        /* title */
        if (win->title) {
            cell.style = win->title_style;
            cell.codepoint = ' ';
            for (int i = 1; i < win->width - 1; ++i)
                fossil_fi_window_put(screen, win->y, win->x + i, &cell);
            int tx = win->x + 2;
            for (const char *p = win->title; *p && tx < win->x + win->width - 2; ++p, ++tx) {
                cell.codepoint = (uint32_t)(unsigned char)*p;
                fossil_fi_window_put(screen, win->y, tx, &cell);
            }
        }
    }

    /* blit content */
    if (win->content) {
        int ox = win->border ? 1 : 0;
        int oy = win->border ? 1 : 0;
        int max_rows = win->border ? win->height - 2 : win->height;
        int max_cols = win->border ? win->width - 2 : win->width;
        int rows = win->content->rows < max_rows ? win->content->rows : max_rows;
        int cols = win->content->cols < max_cols ? win->content->cols : max_cols;
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                fossil_fi_cell_t *src = &win->content->back[r * win->content->cols + c];
                fossil_fi_window_put(screen, win->y + oy + r, win->x + ox + c, src);
            }
        }
    }
}

void fossil_fi_window_draw_all(fossil_fi_screen_t *screen)
{
    if (!screen) return;
    if (fossil_fi_modal_window) {
        fossil_fi_window_draw(fossil_fi_modal_window, screen);
        return;
    }
    /* Draw every window at a z level before advancing, including z ties. */
    bool have_previous = false;
    int32_t previous_z = 0;
    size_t remaining = 0;
    for (fossil_fi_window_node_t *n = fossil_fi_windows; n; n = n->next)
        ++remaining;
    for (size_t drawn = 0; drawn < remaining; ++drawn) {
        bool have_next_z = false;
        int32_t next_z = 0;
        for (fossil_fi_window_node_t *n = fossil_fi_windows; n; n = n->next) {
            fossil_fi_window_t *candidate = n->window;
            if ((!have_previous || candidate->z > previous_z) &&
                (!have_next_z || candidate->z < next_z)) {
                next_z = candidate->z;
                have_next_z = true;
            }
        }
        if (!have_next_z) break;
        for (fossil_fi_window_node_t *n = fossil_fi_windows; n; n = n->next) {
            if (n->window->z == next_z)
                fossil_fi_window_draw(n->window, screen);
        }
        previous_z = next_z;
        have_previous = true;
    }
}

fossil_fi_screen_t *fossil_fi_window_content(fossil_fi_window_t *win)
{
    return win ? win->content : NULL;
}
