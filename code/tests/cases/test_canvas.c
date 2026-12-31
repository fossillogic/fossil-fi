/*
 * -----------------------------------------------------------------------------
 * Project: Fossil Logic
 *
 * performance, cross-platform applications and libraries. The code contained
 * This file is part of the Fossil Logic project, which aims to develop high-
 * herein is subject to the terms and conditions defined in the project license.
 *
 * Author: Michael Gene Brockus (Dreamer)
 *
 * Copyright (C) 2024 Fossil Logic. All rights reserved.
 * -----------------------------------------------------------------------------
 */
#include <fossil/maip/framework.h>

#include "fossil/fi/framework.h"

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Utilities
// * * * * * * * * * * * * * * * * * * * * * * * *
// Setup steps for things like test fixtures and
// mock objects are set here.
// * * * * * * * * * * * * * * * * * * * * * * * *

// Define the test suite and add test cases
FOSSIL_SUITE(c_canvas_suite);

// Setup function for the test suite
FOSSIL_SETUP(c_canvas_suite) {
    // Setup code here
}

// Teardown function for the test suite
FOSSIL_TEARDOWN(c_canvas_suite) {
    // Teardown code here
}

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Cases
// * * * * * * * * * * * * * * * * * * * * * * * *
// The test cases below are provided as samples, inspired
// by the Meson build system's approach of using test cases
// as samples for library usage.
// * * * * * * * * * * * * * * * * * * * * * * * *

// Test: Canvas initialization binds drawing operations to its target screen.
FOSSIL_TEST(c_test_canvas_init) {
    fossil_fi_cell_t back[1];
    back[0].codepoint = 0xDEAD;
    fossil_fi_screen_t screen = {0};
    fossil_fi_canvas_t canvas = {0};

    screen.rows = 1;
    screen.cols = 1;
    screen.back = back;

    fossil_fi_canvas_init(&canvas, &screen);
    fossil_fi_canvas_put(&canvas, 0, 0, 'C', NULL);

    ASSUME_ITS_EQUAL_PTR(canvas.target, &screen);
    ASSUME_ITS_EQUAL_U32(back[0].codepoint, 'C');
}

// Test: A NULL style uses the canvas default style.
FOSSIL_TEST(c_test_canvas_default_style) {
    fossil_fi_cell_t back[1];
    back[0].codepoint = 0xDEAD;
    fossil_fi_screen_t screen = {0};
    fossil_fi_canvas_t canvas = {0};
    fossil_fi_style_t style = {
        .fg = FOSSIL_FI_COLOR_GREEN,
        .bg = FOSSIL_FI_COLOR_DEFAULT,
        .attrs = FOSSIL_FI_ATTR_BOLD
    };

    screen.rows = 1;
    screen.cols = 1;
    screen.back = back;
    fossil_fi_canvas_init(&canvas, &screen);
    canvas.default_style = style;

    fossil_fi_canvas_put(&canvas, 0, 0, 'D', NULL);

    ASSUME_ITS_EQUAL_U32(back[0].codepoint, 'D');
    ASSUME_ITS_EQUAL_I32(back[0].style.fg, style.fg);
    ASSUME_ITS_EQUAL_I32(back[0].style.bg, style.bg);
    ASSUME_ITS_EQUAL_I32(back[0].style.attrs, style.attrs);
}

// Test: Canvas put writes a codepoint and the requested style.
FOSSIL_TEST(c_test_canvas_put) {
    fossil_fi_cell_t back[4];
    for (int i = 0; i < 4; ++i) back[i].codepoint = 0xDEAD;
    fossil_fi_screen_t screen = {0};
    fossil_fi_canvas_t canvas = {0};
    fossil_fi_style_t style = {
        .fg = FOSSIL_FI_COLOR_GREEN,
        .bg = FOSSIL_FI_COLOR_DEFAULT,
        .attrs = FOSSIL_FI_ATTR_BOLD
    };

    screen.rows = 2;
    screen.cols = 2;
    screen.back = back;
    fossil_fi_canvas_init(&canvas, &screen);

    fossil_fi_canvas_put(&canvas, 1, 0, 'A', &style);

    ASSUME_ITS_EQUAL_U32(back[1].codepoint, 'A');
    ASSUME_ITS_EQUAL_I32(back[1].style.fg, style.fg);
    ASSUME_ITS_EQUAL_I32(back[1].style.attrs, style.attrs);
}

// Test: Horizontal and vertical lines draw their codepoint across the target.
FOSSIL_TEST(c_test_canvas_lines) {
    fossil_fi_cell_t back[9];
    for (int i = 0; i < 9; ++i) back[i].codepoint = 0xDEAD;
    fossil_fi_screen_t screen = {0};
    fossil_fi_canvas_t canvas = {0};
    fossil_fi_style_t style = {
        .fg = FOSSIL_FI_COLOR_CYAN,
        .bg = FOSSIL_FI_COLOR_DEFAULT,
        .attrs = FOSSIL_FI_ATTR_UNDERLINE
    };

    screen.rows = 3;
    screen.cols = 3;
    screen.back = back;
    fossil_fi_canvas_init(&canvas, &screen);

    fossil_fi_canvas_hline(&canvas, 0, 0, 3, '-', &style);
    fossil_fi_canvas_vline(&canvas, 2, 0, 3, '|', &style);

    ASSUME_ITS_EQUAL_U32(back[0].codepoint, '-');
    ASSUME_ITS_EQUAL_U32(back[1].codepoint, '-');
    ASSUME_ITS_EQUAL_U32(back[2].codepoint, '|');
    ASSUME_ITS_EQUAL_U32(back[5].codepoint, '|');
    ASSUME_ITS_EQUAL_U32(back[8].codepoint, '|');
    ASSUME_ITS_EQUAL_I32(back[5].style.fg, style.fg);
}

// Test: Canvas rectangles support both outline and filled drawing.
FOSSIL_TEST(c_test_canvas_rect) {
    fossil_fi_cell_t back[16];
    for (int i = 0; i < 16; ++i) back[i].codepoint = 0xDEAD;
    fossil_fi_screen_t screen = {0};
    fossil_fi_canvas_t canvas = {0};
    fossil_fi_style_t style = {
        .fg = FOSSIL_FI_COLOR_RED,
        .bg = FOSSIL_FI_COLOR_DEFAULT,
        .attrs = FOSSIL_FI_ATTR_BOLD
    };

    screen.rows = 4;
    screen.cols = 4;
    screen.back = back;
    fossil_fi_canvas_init(&canvas, &screen);

    fossil_fi_canvas_rect(&canvas, 0, 0, 3, 3, '#', &style, false);
    fossil_fi_canvas_rect(&canvas, 1, 1, 2, 2, '*', &style, true);

    ASSUME_ITS_EQUAL_U32(back[0].codepoint, '#');
    ASSUME_ITS_EQUAL_U32(back[1].codepoint, '#');
    ASSUME_ITS_EQUAL_U32(back[4].codepoint, '#');
    ASSUME_ITS_EQUAL_U32(back[5].codepoint, '*');
    ASSUME_ITS_EQUAL_U32(back[6].codepoint, '*');
    ASSUME_ITS_EQUAL_U32(back[9].codepoint, '*');
    ASSUME_ITS_EQUAL_U32(back[10].codepoint, '*');
}

// Test: Canvas text writes consecutive characters with the supplied style.
FOSSIL_TEST(c_test_canvas_text) {
    fossil_fi_cell_t back[3];
    for (int i = 0; i < 3; ++i) back[i].codepoint = 0xDEAD;
    fossil_fi_screen_t screen = {0};
    fossil_fi_canvas_t canvas = {0};
    fossil_fi_style_t style = {
        .fg = FOSSIL_FI_COLOR_CYAN,
        .bg = FOSSIL_FI_COLOR_DEFAULT,
        .attrs = FOSSIL_FI_ATTR_UNDERLINE
    };

    screen.rows = 1;
    screen.cols = 3;
    screen.back = back;
    fossil_fi_canvas_init(&canvas, &screen);

    fossil_fi_canvas_text(&canvas, 0, 0, "Hi!", &style);

    ASSUME_ITS_EQUAL_U32(back[0].codepoint, 'H');
    ASSUME_ITS_EQUAL_U32(back[1].codepoint, 'i');
    ASSUME_ITS_EQUAL_U32(back[2].codepoint, '!');
    ASSUME_ITS_EQUAL_I32(back[1].style.fg, style.fg);
    ASSUME_ITS_EQUAL_I32(back[1].style.attrs, style.attrs);
}

// Test: Blitting copies source cells into the requested canvas region.
FOSSIL_TEST(c_test_canvas_blit) {
    fossil_fi_cell_t back[4];
    for (int i = 0; i < 4; ++i) back[i].codepoint = 0xDEAD;
    fossil_fi_cell_t source[2] = {
        {
            .codepoint = 'X',
            .style = {
                .fg = FOSSIL_FI_COLOR_RED,
                .bg = FOSSIL_FI_COLOR_DEFAULT,
                .attrs = FOSSIL_FI_ATTR_BOLD
            }
        },
        {
            .codepoint = 'Y',
            .style = {
                .fg = FOSSIL_FI_COLOR_BLUE,
                .bg = FOSSIL_FI_COLOR_DEFAULT,
                .attrs = FOSSIL_FI_ATTR_UNDERLINE
            }
        }
    };
    fossil_fi_screen_t screen = {0};
    fossil_fi_canvas_t canvas = {0};

    screen.rows = 2;
    screen.cols = 2;
    screen.back = back;
    fossil_fi_canvas_init(&canvas, &screen);

    fossil_fi_canvas_blit(&canvas, 0, 1, source, 2, 1);

    ASSUME_ITS_EQUAL_U32(back[2].codepoint, 'X');
    ASSUME_ITS_EQUAL_U32(back[3].codepoint, 'Y');
    ASSUME_ITS_EQUAL_I32(back[2].style.fg, source[0].style.fg);
    ASSUME_ITS_EQUAL_I32(back[3].style.attrs, source[1].style.attrs);
}

// Test: Drawing is clipped by the target screen at negative and upper bounds.
FOSSIL_TEST(c_test_canvas_clipping) {
    fossil_fi_cell_t back[4];
    for (int i = 0; i < 4; ++i) back[i].codepoint = 0xDEAD;
    fossil_fi_screen_t screen = {0};
    fossil_fi_canvas_t canvas = {0};

    screen.rows = 2;
    screen.cols = 2;
    screen.back = back;
    fossil_fi_canvas_init(&canvas, &screen);

    fossil_fi_canvas_put(&canvas, -1, 0, 'X', NULL);
    fossil_fi_canvas_put(&canvas, 2, 0, 'X', NULL);
    fossil_fi_canvas_put(&canvas, 0, -1, 'X', NULL);
    fossil_fi_canvas_put(&canvas, 0, 2, 'X', NULL);
    fossil_fi_canvas_hline(&canvas, -1, 1, 3, 'H', NULL);

    ASSUME_ITS_EQUAL_U32(back[0].codepoint, 0xDEAD);
    ASSUME_ITS_EQUAL_U32(back[1].codepoint, 0xDEAD);
    ASSUME_ITS_EQUAL_U32(back[2].codepoint, 'H');
    ASSUME_ITS_EQUAL_U32(back[3].codepoint, 'H');
}

// Test: Null targets and invalid drawing inputs are harmless no-ops.
FOSSIL_TEST(c_test_canvas_invalid_inputs) {
    fossil_fi_cell_t back[1] = {{ 0xDEAD, { 0 } }};
    fossil_fi_cell_t source[1] = {{ 'X', { 0 } }};
    fossil_fi_screen_t screen = {0};
    fossil_fi_canvas_t canvas = {0};

    screen.rows = 1;
    screen.cols = 1;
    screen.back = back;
    fossil_fi_canvas_init(&canvas, &screen);
    canvas.target = NULL;

    fossil_fi_canvas_put(&canvas, 0, 0, 'X', NULL);
    fossil_fi_canvas_hline(&canvas, 0, 0, 0, 'X', NULL);
    fossil_fi_canvas_vline(&canvas, 0, 0, -1, 'X', NULL);
    fossil_fi_canvas_rect(&canvas, 0, 0, 0, 1, 'X', NULL, true);
    fossil_fi_canvas_text(&canvas, 0, 0, NULL, NULL);
    fossil_fi_canvas_blit(&canvas, 0, 0, NULL, 1, 1);
    fossil_fi_canvas_blit(&canvas, 0, 0, source, 0, 1);

    ASSUME_ITS_EQUAL_U32(back[0].codepoint, 0xDEAD);
}

// Test: Cursor drawing honors visibility and custom codepoints.
FOSSIL_TEST(c_test_canvas_draw_cursor) {
    fossil_fi_cell_t back[4];
    for (int i = 0; i < 4; ++i) back[i].codepoint = 0xDEAD;
    fossil_fi_screen_t screen = {0};
    fossil_fi_canvas_t canvas = {0};
    fossil_fi_style_t style = {
        .fg = FOSSIL_FI_COLOR_CYAN,
        .bg = FOSSIL_FI_COLOR_DEFAULT,
        .attrs = FOSSIL_FI_ATTR_BOLD
    };

    screen.rows = 2;
    screen.cols = 2;
    screen.back = back;
    fossil_fi_canvas_init(&canvas, &screen);

    fossil_fi_canvas_draw_cursor(&canvas, 0, 0, FOSSIL_FI_CURSOR_CUSTOM,
                                 &style, '@', false);
    ASSUME_ITS_EQUAL_U32(back[0].codepoint, 0xDEAD);

    fossil_fi_canvas_draw_cursor(&canvas, 1, 0, FOSSIL_FI_CURSOR_CUSTOM,
                                 &style, '@', true);
    ASSUME_ITS_EQUAL_U32(back[1].codepoint, '@');
    ASSUME_ITS_EQUAL_I32(back[1].style.fg, style.fg);
    ASSUME_ITS_EQUAL_I32(back[1].style.attrs, style.attrs);
}

// Test: Bevel drawing modifies cells and applies raised/sunken attributes.
FOSSIL_TEST(c_test_canvas_draw_bevel) {
    fossil_fi_cell_t back[9];
    for (int i = 0; i < 9; ++i) back[i].codepoint = 0xDEAD;
    fossil_fi_screen_t screen = {0};
    fossil_fi_canvas_t canvas = {0};
    fossil_fi_style_t style = {
        .fg = FOSSIL_FI_COLOR_WHITE,
        .bg = FOSSIL_FI_COLOR_DEFAULT,
        .attrs = 0
    };

    screen.rows = 3;
    screen.cols = 3;
    screen.back = back;
    fossil_fi_canvas_init(&canvas, &screen);

    fossil_fi_canvas_draw_bevel(&canvas, 0, 0, 3, 3, true, &style);

    ASSUME_NOT_EQUAL_U32(back[0].codepoint, 0xDEAD);
    ASSUME_NOT_EQUAL_U32(back[8].codepoint, 0xDEAD);
    ASSUME_ITS_EQUAL_I32(back[0].style.attrs, FOSSIL_FI_ATTR_BOLD);
    ASSUME_ITS_EQUAL_I32(back[8].style.attrs, FOSSIL_FI_ATTR_DIM);
}

// Test: Art rows are drawn at consecutive canvas positions; empty rows are skipped.
FOSSIL_TEST(c_test_canvas_draw_art) {
    fossil_fi_cell_t back[9];
    for (int i = 0; i < 9; ++i) back[i].codepoint = 0xDEAD;
    fossil_fi_screen_t screen = {0};
    fossil_fi_canvas_t canvas = {0};
    const char *art[] = { "AB", "", "C" };
    fossil_fi_style_t style = {
        .fg = FOSSIL_FI_COLOR_GREEN,
        .bg = FOSSIL_FI_COLOR_DEFAULT,
        .attrs = FOSSIL_FI_ATTR_UNDERLINE
    };

    screen.rows = 3;
    screen.cols = 3;
    screen.back = back;
    fossil_fi_canvas_init(&canvas, &screen);

    fossil_fi_canvas_draw_art(&canvas, 1, 0, art, 3, &style);

    ASSUME_ITS_EQUAL_U32(back[1].codepoint, 'A');
    ASSUME_ITS_EQUAL_U32(back[2].codepoint, 'B');
    ASSUME_ITS_EQUAL_U32(back[4].codepoint, 0xDEAD);
    ASSUME_ITS_EQUAL_U32(back[7].codepoint, 'C');
    ASSUME_ITS_EQUAL_I32(back[7].style.fg, style.fg);
    ASSUME_ITS_EQUAL_I32(back[7].style.attrs, style.attrs);
}

//

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Pool
// * * * * * * * * * * * * * * * * * * * * * * * *
FOSSIL_TEST_GROUP(c_canvas_tests) {
    FOSSIL_ADD_TEST(c_canvas_suite, c_test_canvas_init);
    FOSSIL_ADD_TEST(c_canvas_suite, c_test_canvas_default_style);
    FOSSIL_ADD_TEST(c_canvas_suite, c_test_canvas_put);
    FOSSIL_ADD_TEST(c_canvas_suite, c_test_canvas_lines);
    FOSSIL_ADD_TEST(c_canvas_suite, c_test_canvas_rect);
    FOSSIL_ADD_TEST(c_canvas_suite, c_test_canvas_text);
    FOSSIL_ADD_TEST(c_canvas_suite, c_test_canvas_blit);
    FOSSIL_ADD_TEST(c_canvas_suite, c_test_canvas_clipping);
    FOSSIL_ADD_TEST(c_canvas_suite, c_test_canvas_invalid_inputs);
    FOSSIL_ADD_TEST(c_canvas_suite, c_test_canvas_draw_cursor);
    FOSSIL_ADD_TEST(c_canvas_suite, c_test_canvas_draw_bevel);
    FOSSIL_ADD_TEST(c_canvas_suite, c_test_canvas_draw_art);

    FOSSIL_ADD_SUITE(c_canvas_suite);
}
