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
FOSSIL_SUITE(cpp_canvas_suite);

// Setup function for the test suite
FOSSIL_SETUP(cpp_canvas_suite) {
    // Setup code here
}

// Teardown function for the test suite
FOSSIL_TEARDOWN(cpp_canvas_suite) {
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
FOSSIL_TEST(cpp_test_canvas_init) {
    fossil_fi_cell_t back[1] = {};
    fossil_fi_screen_t screen = {};
    fossil::fi::Style style;

    screen.rows = 1;
    screen.cols = 1;
    screen.back = back;
    fossil::fi::Canvas canvas(&screen);

    canvas.put(0, 0, 'C', style);

    ASSUME_ITS_EQUAL_PTR(canvas.handle()->target, &screen);
    ASSUME_ITS_EQUAL_U32(back[0].codepoint, 'C');
}

// Test: Canvas can bind directly to a Screen wrapper.
FOSSIL_TEST(cpp_test_canvas_init_with_screen) {
    fossil::fi::Terminal terminal;
    fossil::fi::Screen screen(terminal);
    fossil::fi::Canvas canvas(screen);

    ASSUME_ITS_EQUAL_PTR(canvas.handle()->target, screen.handle());
}

// Test: Canvas put writes a codepoint and the requested style.
FOSSIL_TEST(cpp_test_canvas_put) {
    fossil_fi_cell_t back[4] = {};
    fossil_fi_screen_t screen = {};
    fossil::fi::Style style;

    style.handle()->fg = FOSSIL_FI_COLOR_GREEN;
    style.handle()->bg = FOSSIL_FI_COLOR_DEFAULT;
    style.handle()->attrs = FOSSIL_FI_ATTR_BOLD;

    screen.rows = 2;
    screen.cols = 2;
    screen.back = back;
    fossil::fi::Canvas canvas(&screen);
    canvas.put(1, 0, 'A', style);

    ASSUME_ITS_EQUAL_U32(back[1].codepoint, 'A');
    ASSUME_ITS_EQUAL_U32(back[1].style.fg, style.handle()->fg);
    ASSUME_ITS_EQUAL_U32(back[1].style.attrs, style.handle()->attrs);
}

// Test: Horizontal and vertical lines draw their codepoint across the target.
FOSSIL_TEST(cpp_test_canvas_lines) {
    fossil_fi_cell_t back[9] = {};
    fossil_fi_screen_t screen = {};
    fossil::fi::Style style;

    style.handle()->fg = FOSSIL_FI_COLOR_CYAN;
    style.handle()->bg = FOSSIL_FI_COLOR_DEFAULT;
    style.handle()->attrs = FOSSIL_FI_ATTR_UNDERLINE;

    screen.rows = 3;
    screen.cols = 3;
    screen.back = back;
    fossil::fi::Canvas canvas(&screen);
    canvas.hline(0, 0, 3, '-', style);
    canvas.vline(2, 0, 3, '|', style);

    ASSUME_ITS_EQUAL_U32(back[0].codepoint, '-');
    ASSUME_ITS_EQUAL_U32(back[1].codepoint, '-');
    ASSUME_ITS_EQUAL_U32(back[2].codepoint, '|');
    ASSUME_ITS_EQUAL_U32(back[5].codepoint, '|');
    ASSUME_ITS_EQUAL_U32(back[8].codepoint, '|');
    ASSUME_ITS_EQUAL_U32(back[5].style.fg, style.handle()->fg);
}

// Test: Canvas rectangles support both outline and filled drawing.
FOSSIL_TEST(cpp_test_canvas_rect) {
    fossil_fi_cell_t back[16] = {};
    fossil_fi_screen_t screen = {};
    fossil::fi::Style style;

    style.handle()->fg = FOSSIL_FI_COLOR_RED;
    style.handle()->bg = FOSSIL_FI_COLOR_DEFAULT;
    style.handle()->attrs = FOSSIL_FI_ATTR_BOLD;

    screen.rows = 4;
    screen.cols = 4;
    screen.back = back;
    fossil::fi::Canvas canvas(&screen);
    canvas.rect(0, 0, 3, 3, '#', style, false);
    canvas.rect(1, 1, 2, 2, '*', style, true);

    ASSUME_ITS_EQUAL_U32(back[0].codepoint, '#');
    ASSUME_ITS_EQUAL_U32(back[1].codepoint, '#');
    ASSUME_ITS_EQUAL_U32(back[4].codepoint, '#');
    ASSUME_ITS_EQUAL_U32(back[5].codepoint, '*');
    ASSUME_ITS_EQUAL_U32(back[6].codepoint, '*');
    ASSUME_ITS_EQUAL_U32(back[9].codepoint, '*');
    ASSUME_ITS_EQUAL_U32(back[10].codepoint, '*');
}

// Test: Canvas text writes consecutive characters with the supplied style.
FOSSIL_TEST(cpp_test_canvas_text) {
    fossil_fi_cell_t back[3] = {};
    fossil_fi_screen_t screen = {};
    fossil::fi::Style style;

    style.handle()->fg = FOSSIL_FI_COLOR_CYAN;
    style.handle()->bg = FOSSIL_FI_COLOR_DEFAULT;
    style.handle()->attrs = FOSSIL_FI_ATTR_UNDERLINE;

    screen.rows = 1;
    screen.cols = 3;
    screen.back = back;
    fossil::fi::Canvas canvas(&screen);
    canvas.text(0, 0, "Hi!", style);

    ASSUME_ITS_EQUAL_U32(back[0].codepoint, 'H');
    ASSUME_ITS_EQUAL_U32(back[1].codepoint, 'i');
    ASSUME_ITS_EQUAL_U32(back[2].codepoint, '!');
    ASSUME_ITS_EQUAL_U32(back[1].style.fg, style.handle()->fg);
    ASSUME_ITS_EQUAL_U32(back[1].style.attrs, style.handle()->attrs);
}

// Test: Canvas ignores null text and non-positive drawing dimensions.
FOSSIL_TEST(cpp_test_canvas_ignores_empty_draws) {
    fossil_fi_cell_t back[4] = {};
    fossil_fi_screen_t screen = {};
    fossil::fi::Style style;

    screen.rows = 2;
    screen.cols = 2;
    screen.back = back;
    fossil::fi::Canvas canvas(&screen);

    canvas.hline(0, 0, 0, '-', style);
    canvas.hline(0, 0, -1, '-', style);
    canvas.vline(0, 0, 0, '|', style);
    canvas.vline(0, 0, -1, '|', style);
    canvas.rect(0, 0, 0, 2, '#', style, true);
    canvas.rect(0, 0, 2, -1, '#', style, false);
    canvas.text(0, 0, nullptr, style);

    for (const auto& cell : back) {
        ASSUME_ITS_EQUAL_U32(cell.codepoint, 0);
    }
}

// Test: Blit copies both codepoints and styles from a row-major source block.
FOSSIL_TEST(cpp_test_canvas_blit) {
    fossil_fi_cell_t back[4] = {};
    fossil_fi_cell_t source[4] = {};
    fossil_fi_screen_t screen = {};

    screen.rows = 2;
    screen.cols = 2;
    screen.back = back;
    fossil::fi::Canvas canvas(&screen);

    source[0].codepoint = 'A';
    source[0].style.fg = FOSSIL_FI_COLOR_GREEN;
    source[1].codepoint = 'B';
    source[2].codepoint = 'C';
    source[3].codepoint = 'D';
    source[3].style.attrs = FOSSIL_FI_ATTR_BOLD;

    canvas.blit(0, 0, source, 2, 2);

    for (int i = 0; i < 4; ++i) {
        ASSUME_ITS_EQUAL_U32(back[i].codepoint, source[i].codepoint);
    }
    ASSUME_ITS_EQUAL_U32(back[0].style.fg, source[0].style.fg);
    ASSUME_ITS_EQUAL_U32(back[3].style.attrs, source[3].style.attrs);
}

// Test: Canvas artwork copies each row of text to the target screen.
FOSSIL_TEST(cpp_test_canvas_draw_art) {
    fossil_fi_cell_t back[4] = {};
    fossil_fi_screen_t screen = {};
    const char *art[] = {"AB", "CD"};
    fossil::fi::Style style;

    screen.rows = 2;
    screen.cols = 2;
    screen.back = back;
    fossil::fi::Canvas canvas(&screen);
    canvas.draw_art(0, 0, art, 2, style);

    ASSUME_ITS_EQUAL_U32(back[0].codepoint, 'A');
    ASSUME_ITS_EQUAL_U32(back[1].codepoint, 'B');
    ASSUME_ITS_EQUAL_U32(back[2].codepoint, 'C');
    ASSUME_ITS_EQUAL_U32(back[3].codepoint, 'D');
}

// Test: Invisible cursors do not modify the target screen.
FOSSIL_TEST(cpp_test_canvas_draw_cursor_invisible) {
    fossil_fi_cell_t back[1] = {};
    fossil_fi_screen_t screen = {};
    fossil::fi::Style style;

    screen.rows = 1;
    screen.cols = 1;
    screen.back = back;
    fossil::fi::Canvas canvas(&screen);
    canvas.draw_cursor(0, 0, static_cast<fossil_fi_cursor_shape_t>(0),
                       style, 'X', false);

    ASSUME_ITS_EQUAL_U32(back[0].codepoint, 0);
}

// Test: Canvas can draw both raised and sunken bevels.
FOSSIL_TEST(cpp_test_canvas_bevel) {
    fossil_fi_cell_t back[9] = {};
    fossil_fi_screen_t screen = {};
    fossil::fi::Style style;

    screen.rows = 3;
    screen.cols = 3;
    screen.back = back;
    fossil::fi::Canvas canvas(&screen);
    canvas.bevel(0, 0, 3, 3, true, style);
    canvas.bevel(0, 0, 3, 3, false, style);

    ASSUME_ITS_EQUAL_PTR(canvas.handle()->target, &screen);
}

// Test: A canvas with a null target safely ignores drawing operations.
FOSSIL_TEST(cpp_test_canvas_null_target) {
    fossil_fi_cell_t source[1] = {};
    fossil::fi::Canvas canvas(static_cast<fossil_fi_screen_t*>(nullptr));
    fossil::fi::Style style;

    canvas.put(0, 0, 'X', style);
    canvas.hline(0, 0, 1, '-', style);
    canvas.vline(0, 0, 1, '|', style);
    canvas.rect(0, 0, 1, 1, '#', style, true);
    canvas.text(0, 0, "text", style);
    canvas.blit(0, 0, source, 1, 1);

    ASSUME_ITS_CNULL(canvas.handle()->target);
}

//

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Pool
// * * * * * * * * * * * * * * * * * * * * * * * *
FOSSIL_TEST_GROUP(cpp_canvas_tests) {
    FOSSIL_ADD_TEST(cpp_canvas_suite, cpp_test_canvas_init);
    FOSSIL_ADD_TEST(cpp_canvas_suite, cpp_test_canvas_init_with_screen);
    FOSSIL_ADD_TEST(cpp_canvas_suite, cpp_test_canvas_put);
    FOSSIL_ADD_TEST(cpp_canvas_suite, cpp_test_canvas_lines);
    FOSSIL_ADD_TEST(cpp_canvas_suite, cpp_test_canvas_rect);
    FOSSIL_ADD_TEST(cpp_canvas_suite, cpp_test_canvas_text);
    FOSSIL_ADD_TEST(cpp_canvas_suite, cpp_test_canvas_ignores_empty_draws);
    FOSSIL_ADD_TEST(cpp_canvas_suite, cpp_test_canvas_blit);
    FOSSIL_ADD_TEST(cpp_canvas_suite, cpp_test_canvas_draw_art);
    FOSSIL_ADD_TEST(cpp_canvas_suite, cpp_test_canvas_draw_cursor_invisible);
    FOSSIL_ADD_TEST(cpp_canvas_suite, cpp_test_canvas_bevel);
    FOSSIL_ADD_TEST(cpp_canvas_suite, cpp_test_canvas_null_target);

    FOSSIL_ADD_SUITE(cpp_canvas_suite);
}
