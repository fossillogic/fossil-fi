/**
 * -----------------------------------------------------------------------------
 * Project: Fossil Logic — Fossil Fi
 * terminal.c — low-level terminal control (stubs + portable ANSI path)
 * Licensed under Apache-2.0. Copyright (C) 2013-Current Fossil Logic.
 * -----------------------------------------------------------------------------
 */
#include "fossil/fi/terminal.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>

#if defined(_WIN32) || defined(_WIN64)
#  include <windows.h>
#else
#  include <unistd.h>
#  include <sys/ioctl.h>
#  include <termios.h>
#endif

/* Keep terminal state per terminal instance rather than in process-wide
 * statics, so multiple instances can be enabled and restored independently. */
typedef struct fossil_fi_terminal_platform_state {
#if defined(_WIN32) || defined(_WIN64)
    HANDLE input;
    HANDLE output;
    DWORD original_input_mode;
    DWORD original_output_mode;
    int input_mode_saved;
    int output_mode_changed;
    int input_mode_unavailable;
#else
    struct termios original_input_mode;
    int input_mode_saved;
    int input_mode_unavailable;
#endif
} fossil_fi_terminal_platform_state_t;

static fossil_fi_terminal_platform_state_t *terminal_state(fossil_fi_terminal_t *this_term)
{
    return this_term ? (fossil_fi_terminal_platform_state_t *)this_term->platform : NULL;
}

int32_t fossil_fi_terminal_init(fossil_fi_terminal_t *this_term)
{
    if (!this_term) return -1;

    /* Re-initialising an existing instance must not discard an active raw
     * mode or leak the platform state allocated by the previous init. */
    if (this_term->platform)
        fossil_fi_terminal_shutdown(this_term);

    memset(this_term, 0, sizeof(*this_term));
    fossil_fi_terminal_platform_state_t *state =
        (fossil_fi_terminal_platform_state_t *)calloc(1, sizeof(*state));
    if (!state) return -1;
    this_term->platform = state;
    this_term->cursor_visible = true;
    this_term->raw_mode = false;
    this_term->alt_screen = false;
#if defined(_WIN32) || defined(_WIN64)
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#ifndef ENABLE_VIRTUAL_TERMINAL_INPUT
#define ENABLE_VIRTUAL_TERMINAL_INPUT 0x0200
#endif
    state->input = GetStdHandle(STD_INPUT_HANDLE);
    state->output = GetStdHandle(STD_OUTPUT_HANDLE);
    if (state->output && state->output != INVALID_HANDLE_VALUE &&
        GetConsoleMode(state->output, &state->original_output_mode)) {
        DWORD vt_mode = state->original_output_mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING;
        if (SetConsoleMode(state->output, vt_mode))
            state->output_mode_changed =
                (vt_mode != state->original_output_mode);
    }
#endif
    return fossil_fi_terminal_query_size(this_term);
}

void fossil_fi_terminal_shutdown(fossil_fi_terminal_t *this_term)
{
    if (!this_term) return;

    /* Restore terminal input first so cleanup escapes are emitted only after
     * the terminal is back in normal/line-input mode.  This is required on
     * both Windows consoles and POSIX terminals. */
    if (this_term->raw_mode)
        fossil_fi_terminal_set_raw(this_term, false);

    if (!this_term->cursor_visible)
        fossil_fi_terminal_set_cursor_visible(this_term, true);
    if (this_term->alt_screen)
        fossil_fi_terminal_set_alt_screen(this_term, false);

#if defined(_WIN32) || defined(_WIN64)
    fossil_fi_terminal_platform_state_t *state = terminal_state(this_term);
    if (state && state->output_mode_changed && state->output &&
        state->output != INVALID_HANDLE_VALUE) {
        /* Restore the complete mode, rather than only toggling VT processing.
         * This also avoids retaining an output-mode change after re-init. */
        SetConsoleMode(state->output, state->original_output_mode);
    }
#endif
    free(this_term->platform);
    this_term->platform = NULL;
}

int32_t fossil_fi_terminal_set_raw(fossil_fi_terminal_t *this_term, bool enable)
{
    if (!this_term) return -1;
#if defined(_WIN32) || defined(_WIN64)
    fossil_fi_terminal_platform_state_t *state = terminal_state(this_term);
    if (!state) return -1;

    if (enable && !this_term->raw_mode) {
        if (!state->input || state->input == INVALID_HANDLE_VALUE) {
            state->input_mode_unavailable = 1;
            this_term->raw_mode = true;
            return 0;
        }
        if (!state->input_mode_saved) {
            if (!GetConsoleMode(state->input, &state->original_input_mode)) {
                /* Redirected or pipe-based input has no console mode to edit.
                 * Match the POSIX behaviour and keep the no-op lifecycle safe. */
                state->input_mode_unavailable = 1;
                this_term->raw_mode = true;
                return 0;
            }
            state->input_mode_saved = 1;
        }

        DWORD raw_mode = state->original_input_mode;
        raw_mode &= ~(ENABLE_ECHO_INPUT | ENABLE_LINE_INPUT | ENABLE_PROCESSED_INPUT);
        raw_mode |= ENABLE_VIRTUAL_TERMINAL_INPUT;
        if (!SetConsoleMode(state->input, raw_mode)) {
            state->input_mode_unavailable = 1;
            this_term->raw_mode = true;
            return 0;
        }
        state->input_mode_unavailable = 0;
        this_term->raw_mode = true;
    } else if (!enable && this_term->raw_mode) {
        if (state->input_mode_saved && !state->input_mode_unavailable) {
            if (!SetConsoleMode(state->input, state->original_input_mode)) return -1;
        }
        state->input_mode_unavailable = 0;
        this_term->raw_mode = false;
    }
#else
    fossil_fi_terminal_platform_state_t *state = terminal_state(this_term);
    if (!state) return -1;
    if (enable && !this_term->raw_mode) {
        if (!state->input_mode_saved) {
            if (tcgetattr(STDIN_FILENO, &state->original_input_mode) != 0) {
                /* Non-interactive stdin has no terminal mode to change. Treat
                 * raw mode as a successful no-op so callers can use the same
                 * lifecycle in terminals and redirected/test environments. */
                state->input_mode_unavailable = 1;
                this_term->raw_mode = true;
                return 0;
            }
            state->input_mode_saved = 1;
        }
        struct termios raw = state->original_input_mode;
        raw.c_lflag &= (tcflag_t)~(ICANON | ECHO | ISIG);
        raw.c_iflag &= (tcflag_t)~(IXON | ICRNL);
        raw.c_cc[VMIN]  = 0;
        raw.c_cc[VTIME] = 0;
        if (tcsetattr(STDIN_FILENO, TCSANOW, &raw) != 0) return -1;
        this_term->raw_mode = true;
    } else if (!enable && this_term->raw_mode) {
        if (state->input_mode_saved &&
            tcsetattr(STDIN_FILENO, TCSANOW, &state->original_input_mode) != 0)
            return -1;
        state->input_mode_unavailable = 0;
        this_term->raw_mode = false;
    }
#endif
    return 0;
}

int32_t fossil_fi_terminal_set_alt_screen(fossil_fi_terminal_t *this_term, bool enable)
{
    if (!this_term) return -1;
    if (enable && !this_term->alt_screen) {
        if (fossil_fi_terminal_puts(this_term, "\x1b[?1049h") != 0) return -1;
        this_term->alt_screen = true;
    } else if (!enable && this_term->alt_screen) {
        if (fossil_fi_terminal_puts(this_term, "\x1b[?1049l") != 0) return -1;
        this_term->alt_screen = false;
    }
    return 0;
}

void fossil_fi_terminal_set_cursor_visible(fossil_fi_terminal_t *this_term, bool visible)
{
    if (!this_term) return;
    if (fossil_fi_terminal_puts(this_term, visible ? "\x1b[?25h" : "\x1b[?25l") == 0)
        this_term->cursor_visible = visible;
}

void fossil_fi_terminal_move_cursor(fossil_fi_terminal_t *this_term, int row, int col)
{
    if (!this_term) return;
    if (row < 1) row = 1;
    if (col < 1) col = 1;
    char buf[32];
    snprintf(buf, sizeof(buf), "\x1b[%d;%dH", row, col);
    fossil_fi_terminal_puts(this_term, buf);
}

int32_t fossil_fi_terminal_query_size(fossil_fi_terminal_t *this_term)
{
    if (!this_term) return -1;
#if defined(_WIN32) || defined(_WIN64)
    CONSOLE_SCREEN_BUFFER_INFO csbi;
    if (GetConsoleScreenBufferInfo(GetStdHandle(STD_OUTPUT_HANDLE), &csbi)) {
        this_term->cols = csbi.srWindow.Right - csbi.srWindow.Left + 1;
        this_term->rows = csbi.srWindow.Bottom - csbi.srWindow.Top + 1;
        return 0;
    }
    this_term->cols = 80;
    this_term->rows = 24;
    return 0;
#else
    struct winsize ws;
    const int fds[] = { STDOUT_FILENO, STDERR_FILENO, STDIN_FILENO };
    for (size_t i = 0; i < sizeof(fds) / sizeof(fds[0]); ++i) {
        if (isatty(fds[i]) && ioctl(fds[i], TIOCGWINSZ, &ws) == 0 &&
            ws.ws_col > 0 && ws.ws_row > 0) {
            this_term->cols = ws.ws_col;
            this_term->rows = ws.ws_row;
            return 0;
        }
    }
    const char *columns = getenv("COLUMNS");
    const char *lines = getenv("LINES");
    char *end = NULL;
    long cols = columns ? strtol(columns, &end, 10) : 0;
    if (!columns || end == columns || *end != '\0' || cols < 1 || cols > 65535) cols = 80;
    long rows = lines ? strtol(lines, &end, 10) : 0;
    if (!lines || end == lines || *end != '\0' || rows < 1 || rows > 65535) rows = 24;
    this_term->cols = (int)cols;
    this_term->rows = (int)rows;
    return 0;
#endif
}

int32_t fossil_fi_terminal_write(fossil_fi_terminal_t *this_term, const char *data, size_t len)
{
    if (!this_term) return -1;
    if (!data || len == 0) return 0;
#if defined(_WIN32) || defined(_WIN64)
    fossil_fi_terminal_platform_state_t *state = terminal_state(this_term);
    HANDLE output = state ? state->output : GetStdHandle(STD_OUTPUT_HANDLE);
    if (output && output != INVALID_HANDLE_VALUE) {
        size_t offset = 0;
        while (offset < len) {
            DWORD chunk = (DWORD)((len - offset > 65535) ? 65535 : (len - offset));
            DWORD written = 0;
            if (GetFileType(output) == FILE_TYPE_CHAR) {
                if (!WriteConsoleA(output, data + offset, chunk, &written, NULL))
                    return -1;
            } else {
                if (!WriteFile(output, data + offset, chunk, &written, NULL))
                    return -1;
            }
            if (written == 0) return -1;
            offset += (size_t)written;
        }
        return 0;
    }
#endif
    (void)errno;
    size_t offset = 0;
    while (offset < len) {
        size_t written = fwrite(data + offset, 1, len - offset, stdout);
        offset += written;
        if (written == 0) return -1;
    }
    return fflush(stdout) == 0 ? 0 : -1;
}

int32_t fossil_fi_terminal_puts(fossil_fi_terminal_t *this_term, const char *str)
{
    if (!str) return -1;
    return fossil_fi_terminal_write(this_term, str, strlen(str));
}

void fossil_fi_terminal_clear(fossil_fi_terminal_t *this_term)
{
    if (!this_term) return;
    fossil_fi_terminal_puts(this_term, "\x1b[2J\x1b[H");
}
