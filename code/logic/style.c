/**
 * -----------------------------------------------------------------------------
 * Project: Fossil Logic — Fossil Fi
 * style.c — colour / attribute / markup helpers
 * Licensed under Apache-2.0. Copyright (C) 2013-Current Fossil Logic.
 * -----------------------------------------------------------------------------
 */
#include "fossil/fi/style.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdint.h>

int32_t FOSSIL_FI_COLOR_ENABLE = 1;
int32_t FOSSIL_FI_STYLE_ENABLE = 1;

/* Decode one UTF-8 codepoint. Returns bytes consumed, or -1 for invalid UTF-8. */
int32_t fossil_fi_utf8_decode(const char *text, uint32_t *codepoint)
{
    if (!text || !codepoint || !*text) return -1;

    const unsigned char *s = (const unsigned char *)text;
    uint32_t cp;
    int32_t length;

    if (s[0] < 0x80) {
        cp = s[0];
        length = 1;
    } else if (s[0] >= 0xc2 && s[0] <= 0xdf) {
        cp = s[0] & 0x1f;
        length = 2;
    } else if (s[0] >= 0xe0 && s[0] <= 0xef) {
        cp = s[0] & 0x0f;
        length = 3;
    } else if (s[0] >= 0xf0 && s[0] <= 0xf4) {
        cp = s[0] & 0x07;
        length = 4;
    } else {
        return -1;
    }

    for (int32_t i = 1; i < length; ++i) {
        if (!s[i] || (s[i] & 0xc0) != 0x80) return -1;
        cp = (cp << 6) | (s[i] & 0x3f);
    }
    if ((length == 2 && cp < 0x80) ||
        (length == 3 && cp < 0x800) ||
        (length == 4 && cp < 0x10000) ||
        (cp >= 0xd800 && cp <= 0xdfff) || cp > 0x10ffff) return -1;

    *codepoint = cp;
    return length;
}

typedef struct fossil_fi_unicode_range {
    uint32_t first;
    uint32_t last;
} fossil_fi_unicode_range_t;

static int unicode_in_ranges(uint32_t cp,
                             const fossil_fi_unicode_range_t *ranges,
                             size_t count)
{
    size_t low = 0, high = count;
    while (low < high) {
        size_t mid = low + (high - low) / 2;
        if (cp < ranges[mid].first) high = mid;
        else if (cp > ranges[mid].last) low = mid + 1;
        else return 1;
    }
    return 0;
}

/* wcwidth-style approximation using Unicode combining and wide-character ranges. */
int32_t fossil_fi_wcwidth(uint32_t cp)
{
    static const fossil_fi_unicode_range_t combining[] = {
        {0x0300,0x036f},{0x0483,0x0489},{0x0591,0x05bd},{0x05bf,0x05bf},
        {0x05c1,0x05c2},{0x05c4,0x05c5},{0x05c7,0x05c7},{0x0610,0x061a},
        {0x064b,0x065f},{0x0670,0x0670},{0x06d6,0x06ed},{0x0711,0x0711},
        {0x0730,0x074a},{0x07a6,0x07b0},{0x07eb,0x07f3},{0x0816,0x082d},
        {0x0859,0x085b},{0x08d3,0x0902},{0x093a,0x093c},{0x0941,0x0948},
        {0x094d,0x094d},{0x0951,0x0957},{0x0962,0x0963},{0x0981,0x0981},
        {0x09bc,0x09bc},{0x09c1,0x09c4},{0x09cd,0x09cd},{0x0a01,0x0a02},
        {0x0a3c,0x0a3c},{0x0a41,0x0a51},{0x0abc,0x0abc},{0x0ac1,0x0acd},
        {0x0b01,0x0b01},{0x0b3c,0x0b3c},{0x0b3f,0x0b44},{0x0b4d,0x0b4d},
        {0x0c00,0x0c04},{0x0c3e,0x0c56},{0x0d00,0x0d01},{0x0d3b,0x0d4d},
        {0x0e31,0x0e31},{0x0e34,0x0e3a},{0x0e47,0x0e4e},{0x0eb1,0x0eb1},
        {0x0eb4, 0x0ebc},{0x0ec8,0x0ecd},{0x0f18,0x0f19},{0x0f35,0x0f35},
        {0x0f37,0x0f37},{0x0f39,0x0f39},{0x0f71,0x0f84},{0x0f86,0x0f87},
        {0x0f8d,0x0fbc},{0x102d,0x103e},{0x1058,0x1059},{0x135d,0x135f},
        {0x1712,0x1715},{0x1732,0x1734},{0x1752,0x1753},{0x1772,0x1773},
        {0x17b4,0x17d3},{0x180b,0x180f},{0x1885,0x1886},{0x18a9,0x18a9},
        {0x1920,0x193b},{0x1a17,0x1a1b},{0x1a56,0x1a7f},{0x1ab0,0x1aff},
        {0x1b00,0x1b04},{0x1b34,0x1b44},{0x1b6b,0x1b73},{0x1b80,0x1b82},
        {0x1ba1,0x1bad},{0x1be6,0x1bf3},{0x1c24,0x1c37},{0x1cd0,0x1cd2},
        {0x1cd4,0x1ce8},{0x1ced,0x1ced},{0x1cf2,0x1cf4},{0x1cf8,0x1cf9},
        {0x1dc0,0x1dff},{0x200b,0x200f},{0x202a,0x202e},{0x2060,0x206f},
        {0x20d0,0x20ff},{0x2cef,0x2cf1},{0x2d7f,0x2d7f},{0x2de0,0x2dff},
        {0x302a,0x302f},{0x3099,0x309a},{0xa66f,0xa672},{0xa674,0xa67d},
        {0xa69e,0xa69f},{0xa6f0,0xa6f1},{0xa802,0xa802},{0xa806,0xa806},
        {0xa80b,0xa80b},{0xa825,0xa827},{0xa8c4,0xa8c5},{0xa8e0,0xa8f1},
        {0xa926,0xa92d},{0xa947,0xa953},{0xa980,0xa983},{0xa9b3,0xa9c0},
        {0xaa29,0xaa36},{0xaa43,0xaa43},{0xaa4c,0xaa4d},{0xaa7c,0xaa7c},
        {0xaab0,0xaab0},{0xaab2,0xaab4},{0xaab7,0xaab8},{0xaabe,0xaabf},
        {0xaac1,0xaac1},{0xaaec,0xaaed},{0xaaf6,0xaaf6},{0xabe5,0xabe5},
        {0xabe8,0xabe8},{0xabed,0xabed},{0xfb1e,0xfb1e},{0xfe00,0xfe0f},
        {0xfe20,0xfe2f},{0xfeff,0xfeff},{0xfff9,0xfffb},{0x101fd,0x101fd},
        {0x102e0,0x102e0},{0x10376,0x1037a},{0x10a01,0x10a0f},{0x10a38,0x10a3f},
        {0x10ae5,0x10ae6},{0x11001,0x11001},{0x11038,0x11046},{0x1107f,0x11081},
        {0x11100,0x11102},{0x11127,0x11134},{0x1122f,0x11237},{0x112df,0x112ea},
        {0x11300,0x11301},{0x1133b,0x1133c},{0x11340,0x1134d},{0x11438,0x11446},
        {0x114b3,0x114c3},{0x115b2,0x115c0},{0x11633,0x11640},{0x116ab,0x116b7},
        {0x1171d,0x1172b},{0x11a01,0x11a0a},{0x11a33,0x11a39},{0x11a3b,0x11a3e},
        {0x11a47,0x11a47},{0x11a51,0x11a5b},{0x11a8a,0x11a99},{0x11c30,0x11c3f},
        {0x11c92,0x11ca7},{0x11d31,0x11d47},{0x11d90,0x11d97},{0x11ef3,0x11ef6},
        {0x16af0,0x16af4},{0x16b30,0x16b36},{0x16f8f,0x16f92},{0x1bc9d,0x1bc9e},
        {0x1d167,0x1d169},{0x1d17b,0x1d182},{0x1d185,0x1d18b},{0x1d1aa,0x1d1ad},
        {0x1d242,0x1d244},{0x1da00,0x1da36},{0x1da3b,0x1da6c},{0x1da75,0x1da75},
        {0x1da84,0x1da84},{0x1da9b,0x1da9f},{0x1daa1,0x1daaf},{0x1e000,0x1e02a},
        {0x1e130,0x1e136},{0x1e2ae,0x1e2ae},{0x1e2ec,0x1e2ef},{0x1e8d0,0x1e8d6},
        {0x1e944,0x1e94a},{0xe0100,0xe01ef}
    };
    static const fossil_fi_unicode_range_t wide[] = {
        {0x1100,0x115f},{0x231a,0x231b},{0x2329,0x232a},{0x23e9,0x23ec},
        {0x23f0,0x23f0},{0x23f3,0x23f3},{0x25fd,0x25fe},{0x2614,0x2615},
        {0x2648,0x2653},{0x267f,0x267f},{0x2693,0x2693},{0x26a1,0x26a1},
        {0x26aa,0x26ab},{0x26bd,0x26be},{0x26c4,0x26c5},{0x26ce,0x26ce},
        {0x26d4,0x26d4},{0x26ea,0x26ea},{0x26f2,0x26f3},{0x26f5,0x26f5},
        {0x26fa,0x26fa},{0x26fd,0x26fd},{0x2705,0x2705},{0x270a,0x270b},
        {0x2728,0x2728},{0x274c,0x274c},{0x274e,0x274e},{0x2753,0x2755},
        {0x2757,0x2757},{0x2795,0x2797},{0x27b0,0x27b0},{0x27bf,0x27bf},
        {0x2b1b,0x2b1c},{0x2b50,0x2b50},{0x2b55,0x2b55},{0x2e80,0x303e},
        {0x3041,0x33ff},{0x3400,0x4dbf},{0x4e00,0xa4c6},{0xa960,0xa97c},
        {0xac00,0xd7a3},{0xf900,0xfaff},{0xfe10,0xfe19},{0xfe30,0xfe6b},
        {0xff01,0xff60},{0xffe0,0xffe6},{0x16fe0,0x16fe4},{0x16ff0,0x16ff1},
        {0x17000,0x18cd5},{0x1b000,0x1b2fb},{0x1f004,0x1f004},{0x1f0cf,0x1f0cf},
        {0x1f18e,0x1f18e},{0x1f191,0x1f19a},{0x1f200,0x1f202},{0x1f210,0x1f23b},
        {0x1f240,0x1f248},{0x1f250,0x1f251},{0x1f300,0x1f64f},{0x1f680,0x1f6ff},
        {0x1f7e0,0x1f7eb},{0x1f900,0x1f9ff},{0x1fa70,0x1faff},{0x20000,0x3fffd}
    };

    if (cp == 0) return 0;
    if (cp < 0x20 || (cp >= 0x7f && cp < 0xa0)) return -1;
    if (unicode_in_ranges(cp, combining, sizeof(combining) / sizeof(combining[0]))) return 0;
    if (unicode_in_ranges(cp, wide, sizeof(wide) / sizeof(wide[0]))) return 2;
    return cp <= 0x10ffff ? 1 : -1;
}

/* Return terminal cells occupied by a UTF-8 string; malformed bytes occupy one cell. */
int32_t fossil_fi_utf8_width(const char *text)
{
    if (!text) return -1;
    int32_t cells = 0;
    while (*text) {
        uint32_t cp;
        int32_t bytes = fossil_fi_utf8_decode(text, &cp);
        if (bytes < 0) {
            ++cells;
            ++text;
            continue;
        }
        int32_t width = fossil_fi_wcwidth(cp);
        if (width > 0) cells += width;
        text += bytes;
    }
    return cells;
}

void fossil_fi_style_reset(fossil_fi_style_t *style)
{
    if (!style) return;
    memset(style, 0, sizeof(*style));
    style->fg = FOSSIL_FI_COLOR_DEFAULT;
    style->bg = FOSSIL_FI_COLOR_DEFAULT;
    style->attrs = FOSSIL_FI_ATTR_NONE;
    style->fg_mode = FOSSIL_FI_COLOR_MODE_BASIC;
    style->bg_mode = FOSSIL_FI_COLOR_MODE_BASIC;
}

fossil_fi_color_capability_t fossil_fi_color_detect_capability(void)
{
    const char *colorterm = getenv("COLORTERM");
    const char *term = getenv("TERM");
    if (colorterm && (strstr(colorterm, "truecolor") || strstr(colorterm, "24bit")))
        return FOSSIL_FI_CAPABILITY_TRUECOLOR;
    if (term && (strstr(term, "truecolor") || strstr(term, "24bit") || strstr(term, "direct")))
        return FOSSIL_FI_CAPABILITY_TRUECOLOR;
    if (term && (strstr(term, "256color") || strstr(term, "256-colour") || strstr(term, "256")))
        return FOSSIL_FI_CAPABILITY_256;
    if (term && strstr(term, "color")) return FOSSIL_FI_CAPABILITY_BASIC;
    if (getenv("TERM") || getenv("TERM_PROGRAM")) return FOSSIL_FI_CAPABILITY_BASIC;
    return FOSSIL_FI_CAPABILITY_NONE;
}

/* Short alias kept for libraries that use the colour capability name. */
fossil_fi_color_capability_t fossil_fi_style_detect_capability(void)
{
    return fossil_fi_color_detect_capability();
}

static uint8_t rgb_to_indexed(const fossil_fi_rgb_t *rgb)
{
    if (!rgb) return 0;
    const int32_t levels[6] = {0, 95, 135, 175, 215, 255};
    int32_t best = 16;
    int32_t best_distance = 0x7fffffff;
    for (int32_t i = 16; i < 232; ++i) {
        int32_t n = i - 16;
        int32_t r = levels[(n / 36) % 6];
        int32_t g = levels[(n / 6) % 6];
        int32_t b = levels[n % 6];
        int32_t dr = (int32_t)rgb->red - r;
        int32_t dg = (int32_t)rgb->green - g;
        int32_t db = (int32_t)rgb->blue - b;
        int32_t distance = dr * dr + dg * dg + db * db;
        if (distance < best_distance) {
            best_distance = distance;
            best = i;
        }
    }
    for (int32_t i = 232; i < 256; ++i) {
        int32_t v = 8 + (i - 232) * 10;
        int32_t dr = (int32_t)rgb->red - v;
        int32_t dg = (int32_t)rgb->green - v;
        int32_t db = (int32_t)rgb->blue - v;
        int32_t distance = dr * dr + dg * dg + db * db;
        if (distance < best_distance) {
            best_distance = distance;
            best = i;
        }
    }
    return (uint8_t)best;
}

void fossil_fi_style_set_indexed_fg(fossil_fi_style_t *style, uint8_t index)
{
    if (!style) return;
    style->fg_mode = FOSSIL_FI_COLOR_MODE_INDEXED;
    style->fg_index = index;
}

void fossil_fi_style_set_indexed_bg(fossil_fi_style_t *style, uint8_t index)
{
    if (!style) return;
    style->bg_mode = FOSSIL_FI_COLOR_MODE_INDEXED;
    style->bg_index = index;
}

void fossil_fi_style_set_truecolor_fg(fossil_fi_style_t *style, uint8_t r, uint8_t g, uint8_t b)
{
    if (!style) return;
    style->fg_mode = FOSSIL_FI_COLOR_MODE_TRUECOLOR;
    style->fg_rgb.red = r; style->fg_rgb.green = g; style->fg_rgb.blue = b;
}

void fossil_fi_style_set_truecolor_bg(fossil_fi_style_t *style, uint8_t r, uint8_t g, uint8_t b)
{
    if (!style) return;
    style->bg_mode = FOSSIL_FI_COLOR_MODE_TRUECOLOR;
    style->bg_rgb.red = r; style->bg_rgb.green = g; style->bg_rgb.blue = b;
}

uint8_t fossil_fi_rgb_to_index(uint8_t r, uint8_t g, uint8_t b)
{
    fossil_fi_rgb_t rgb = {r, g, b};
    return rgb_to_indexed(&rgb);
}

static int color_to_ansi_fg(fossil_fi_color_t c)
{
    switch (c) {
        case FOSSIL_FI_COLOR_BLACK:          return 30;
        case FOSSIL_FI_COLOR_RED:            return 31;
        case FOSSIL_FI_COLOR_GREEN:          return 32;
        case FOSSIL_FI_COLOR_YELLOW:         return 33;
        case FOSSIL_FI_COLOR_BLUE:           return 34;
        case FOSSIL_FI_COLOR_MAGENTA:        return 35;
        case FOSSIL_FI_COLOR_CYAN:           return 36;
        case FOSSIL_FI_COLOR_WHITE:          return 37;
        case FOSSIL_FI_COLOR_BRIGHT_BLACK:   return 90;
        case FOSSIL_FI_COLOR_BRIGHT_RED:     return 91;
        case FOSSIL_FI_COLOR_BRIGHT_GREEN:   return 92;
        case FOSSIL_FI_COLOR_BRIGHT_YELLOW:  return 93;
        case FOSSIL_FI_COLOR_BRIGHT_BLUE:    return 94;
        case FOSSIL_FI_COLOR_BRIGHT_MAGENTA: return 95;
        case FOSSIL_FI_COLOR_BRIGHT_CYAN:    return 96;
        case FOSSIL_FI_COLOR_BRIGHT_WHITE:   return 97;
        default: return 39; /* default */
    }
}

static int color_to_ansi_bg(fossil_fi_color_t c)
{
    switch (c) {
        case FOSSIL_FI_COLOR_BLACK:          return 40;
        case FOSSIL_FI_COLOR_RED:            return 41;
        case FOSSIL_FI_COLOR_GREEN:          return 42;
        case FOSSIL_FI_COLOR_YELLOW:         return 43;
        case FOSSIL_FI_COLOR_BLUE:           return 44;
        case FOSSIL_FI_COLOR_MAGENTA:        return 45;
        case FOSSIL_FI_COLOR_CYAN:           return 46;
        case FOSSIL_FI_COLOR_WHITE:          return 47;
        case FOSSIL_FI_COLOR_BRIGHT_BLACK:   return 100;
        case FOSSIL_FI_COLOR_BRIGHT_RED:     return 101;
        case FOSSIL_FI_COLOR_BRIGHT_GREEN:   return 102;
        case FOSSIL_FI_COLOR_BRIGHT_YELLOW:  return 103;
        case FOSSIL_FI_COLOR_BRIGHT_BLUE:    return 104;
        case FOSSIL_FI_COLOR_BRIGHT_MAGENTA: return 105;
        case FOSSIL_FI_COLOR_BRIGHT_CYAN:    return 106;
        case FOSSIL_FI_COLOR_BRIGHT_WHITE:   return 107;
        default: return 49;
    }
}

int32_t fossil_fi_style_to_ansi(const fossil_fi_style_t *style,
                                char *buf, size_t buf_size)
{
    if (!style || !buf || buf_size < 16) return -1;
    if (!FOSSIL_FI_COLOR_ENABLE && !FOSSIL_FI_STYLE_ENABLE) {
        buf[0] = '\0';
        return 0;
    }

    int n = snprintf(buf, buf_size, "\x1b[0");
    if (style->attrs & FOSSIL_FI_ATTR_BOLD)      n += snprintf(buf + n, buf_size - (size_t)n, ";1");
    if (style->attrs & FOSSIL_FI_ATTR_DIM)       n += snprintf(buf + n, buf_size - (size_t)n, ";2");
    if (style->attrs & FOSSIL_FI_ATTR_ITALIC)    n += snprintf(buf + n, buf_size - (size_t)n, ";3");
    if (style->attrs & FOSSIL_FI_ATTR_UNDERLINE) n += snprintf(buf + n, buf_size - (size_t)n, ";4");
    if (style->attrs & FOSSIL_FI_ATTR_BLINK)     n += snprintf(buf + n, buf_size - (size_t)n, ";5");
    if (style->attrs & FOSSIL_FI_ATTR_REVERSE)   n += snprintf(buf + n, buf_size - (size_t)n, ";7");
    if (style->attrs & FOSSIL_FI_ATTR_HIDDEN)    n += snprintf(buf + n, buf_size - (size_t)n, ";8");
    if (style->attrs & FOSSIL_FI_ATTR_STRIKE)    n += snprintf(buf + n, buf_size - (size_t)n, ";9");

    n += snprintf(buf + n, buf_size - (size_t)n, ";%d", color_to_ansi_fg(style->fg));
    n += snprintf(buf + n, buf_size - (size_t)n, ";%d", color_to_ansi_bg(style->bg));
    n += snprintf(buf + n, buf_size - (size_t)n, "m");
    return n;
}

/* Very small markup parser: {red}, {bold}, {bg:yellow}, {red,bold}, {reset} */
int32_t fossil_fi_style_parse_markup(const char *markup,
                                     fossil_fi_style_t *out_style)
{
    if (!markup || !out_style) return -1;
    fossil_fi_style_reset(out_style);
    if (*markup != '{') return -1;

    const char *p = markup + 1;
    char token[32];
    int ti = 0;

    while (*p && *p != '}') {
        if (*p == ',' || *p == ':') {
            token[ti] = '\0';
            /* handle token */
            if (strcmp(token, "reset") == 0) {
                fossil_fi_style_reset(out_style);
            } else if (strcmp(token, "bold") == 0) {
                out_style->attrs |= FOSSIL_FI_ATTR_BOLD;
            } else if (strcmp(token, "dim") == 0) {
                out_style->attrs |= FOSSIL_FI_ATTR_DIM;
            } else if (strcmp(token, "italic") == 0) {
                out_style->attrs |= FOSSIL_FI_ATTR_ITALIC;
            } else if (strcmp(token, "underline") == 0) {
                out_style->attrs |= FOSSIL_FI_ATTR_UNDERLINE;
            } else if (strcmp(token, "bg") == 0) {
                /* next token is the colour name after ':' */
            } else {
                /* try as colour name */
                if (strcmp(token, "red") == 0) out_style->fg = FOSSIL_FI_COLOR_RED;
                else if (strcmp(token, "green") == 0) out_style->fg = FOSSIL_FI_COLOR_GREEN;
                else if (strcmp(token, "blue") == 0) out_style->fg = FOSSIL_FI_COLOR_BLUE;
                else if (strcmp(token, "yellow") == 0) out_style->fg = FOSSIL_FI_COLOR_YELLOW;
                else if (strcmp(token, "cyan") == 0) out_style->fg = FOSSIL_FI_COLOR_CYAN;
                else if (strcmp(token, "magenta") == 0) out_style->fg = FOSSIL_FI_COLOR_MAGENTA;
                else if (strcmp(token, "white") == 0) out_style->fg = FOSSIL_FI_COLOR_WHITE;
                else if (strcmp(token, "black") == 0) out_style->fg = FOSSIL_FI_COLOR_BLACK;
            }
            ti = 0;
            if (*p == ':') {
                /* next token is bg colour */
                p++;
                ti = 0;
                while (*p && *p != '}' && *p != ',') {
                    if (ti < (int)sizeof(token) - 1) token[ti++] = (char)tolower((unsigned char)*p);
                    p++;
                }
                token[ti] = '\0';
                if (strcmp(token, "red") == 0) out_style->bg = FOSSIL_FI_COLOR_RED;
                else if (strcmp(token, "green") == 0) out_style->bg = FOSSIL_FI_COLOR_GREEN;
                else if (strcmp(token, "blue") == 0) out_style->bg = FOSSIL_FI_COLOR_BLUE;
                else if (strcmp(token, "yellow") == 0) out_style->bg = FOSSIL_FI_COLOR_YELLOW;
                else if (strcmp(token, "cyan") == 0) out_style->bg = FOSSIL_FI_COLOR_CYAN;
                else if (strcmp(token, "magenta") == 0) out_style->bg = FOSSIL_FI_COLOR_MAGENTA;
                else if (strcmp(token, "white") == 0) out_style->bg = FOSSIL_FI_COLOR_WHITE;
                else if (strcmp(token, "black") == 0) out_style->bg = FOSSIL_FI_COLOR_BLACK;
                ti = 0;
                continue;
            }
            p++;
            continue;
        }
        if (ti < (int)sizeof(token) - 1)
            token[ti++] = (char)tolower((unsigned char)*p);
        p++;
    }
    if (ti > 0) {
        token[ti] = '\0';
        if (strcmp(token, "bold") == 0) out_style->attrs |= FOSSIL_FI_ATTR_BOLD;
        else if (strcmp(token, "red") == 0) out_style->fg = FOSSIL_FI_COLOR_RED;
        else if (strcmp(token, "green") == 0) out_style->fg = FOSSIL_FI_COLOR_GREEN;
        else if (strcmp(token, "blue") == 0) out_style->fg = FOSSIL_FI_COLOR_BLUE;
        else if (strcmp(token, "yellow") == 0) out_style->fg = FOSSIL_FI_COLOR_YELLOW;
        else if (strcmp(token, "reset") == 0) fossil_fi_style_reset(out_style);
    }
    if (*p == '}') p++;
    return (int32_t)(p - markup);
}

void fossil_fi_style_apply_color(const char *name)
{
    if (!name || !FOSSIL_FI_COLOR_ENABLE) return;

    fossil_fi_color_t color = FOSSIL_FI_COLOR_DEFAULT;
    if (strcmp(name, "black") == 0) color = FOSSIL_FI_COLOR_BLACK;
    else if (strcmp(name, "red") == 0) color = FOSSIL_FI_COLOR_RED;
    else if (strcmp(name, "green") == 0) color = FOSSIL_FI_COLOR_GREEN;
    else if (strcmp(name, "yellow") == 0) color = FOSSIL_FI_COLOR_YELLOW;
    else if (strcmp(name, "blue") == 0) color = FOSSIL_FI_COLOR_BLUE;
    else if (strcmp(name, "magenta") == 0) color = FOSSIL_FI_COLOR_MAGENTA;
    else if (strcmp(name, "cyan") == 0) color = FOSSIL_FI_COLOR_CYAN;
    else if (strcmp(name, "white") == 0) color = FOSSIL_FI_COLOR_WHITE;
    else if (strcmp(name, "bright_black") == 0) color = FOSSIL_FI_COLOR_BRIGHT_BLACK;
    else if (strcmp(name, "bright_red") == 0) color = FOSSIL_FI_COLOR_BRIGHT_RED;
    else if (strcmp(name, "bright_green") == 0) color = FOSSIL_FI_COLOR_BRIGHT_GREEN;
    else if (strcmp(name, "bright_yellow") == 0) color = FOSSIL_FI_COLOR_BRIGHT_YELLOW;
    else if (strcmp(name, "bright_blue") == 0) color = FOSSIL_FI_COLOR_BRIGHT_BLUE;
    else if (strcmp(name, "bright_magenta") == 0) color = FOSSIL_FI_COLOR_BRIGHT_MAGENTA;
    else if (strcmp(name, "bright_cyan") == 0) color = FOSSIL_FI_COLOR_BRIGHT_CYAN;
    else if (strcmp(name, "bright_white") == 0) color = FOSSIL_FI_COLOR_BRIGHT_WHITE;

    printf("\x1b[%dm", color_to_ansi_fg(color));
}

void fossil_fi_style_apply_bg(const char *name)
{
    if (!name || !FOSSIL_FI_COLOR_ENABLE) return;

    fossil_fi_color_t color = FOSSIL_FI_COLOR_DEFAULT;
    if (strcmp(name, "black") == 0) color = FOSSIL_FI_COLOR_BLACK;
    else if (strcmp(name, "red") == 0) color = FOSSIL_FI_COLOR_RED;
    else if (strcmp(name, "green") == 0) color = FOSSIL_FI_COLOR_GREEN;
    else if (strcmp(name, "yellow") == 0) color = FOSSIL_FI_COLOR_YELLOW;
    else if (strcmp(name, "blue") == 0) color = FOSSIL_FI_COLOR_BLUE;
    else if (strcmp(name, "magenta") == 0) color = FOSSIL_FI_COLOR_MAGENTA;
    else if (strcmp(name, "cyan") == 0) color = FOSSIL_FI_COLOR_CYAN;
    else if (strcmp(name, "white") == 0) color = FOSSIL_FI_COLOR_WHITE;
    else if (strcmp(name, "bright_black") == 0) color = FOSSIL_FI_COLOR_BRIGHT_BLACK;
    else if (strcmp(name, "bright_red") == 0) color = FOSSIL_FI_COLOR_BRIGHT_RED;
    else if (strcmp(name, "bright_green") == 0) color = FOSSIL_FI_COLOR_BRIGHT_GREEN;
    else if (strcmp(name, "bright_yellow") == 0) color = FOSSIL_FI_COLOR_BRIGHT_YELLOW;
    else if (strcmp(name, "bright_blue") == 0) color = FOSSIL_FI_COLOR_BRIGHT_BLUE;
    else if (strcmp(name, "bright_magenta") == 0) color = FOSSIL_FI_COLOR_BRIGHT_MAGENTA;
    else if (strcmp(name, "bright_cyan") == 0) color = FOSSIL_FI_COLOR_BRIGHT_CYAN;
    else if (strcmp(name, "bright_white") == 0) color = FOSSIL_FI_COLOR_BRIGHT_WHITE;

    printf("\x1b[%dm", color_to_ansi_bg(color));
}

void fossil_fi_style_apply_attr(const char *name)
{
    if (!name || !FOSSIL_FI_STYLE_ENABLE) return;

    int code = 0;
    if (strcmp(name, "reset") == 0) code = 0;
    else if (strcmp(name, "bold") == 0) code = 1;
    else if (strcmp(name, "dim") == 0) code = 2;
    else if (strcmp(name, "italic") == 0) code = 3;
    else if (strcmp(name, "underline") == 0) code = 4;
    else if (strcmp(name, "blink") == 0) code = 5;
    else if (strcmp(name, "reverse") == 0) code = 7;
    else if (strcmp(name, "hidden") == 0) code = 8;
    else if (strcmp(name, "strike") == 0) code = 9;
    else return;

    printf("\x1b[%dm", code);
}
