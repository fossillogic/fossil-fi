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
FOSSIL_SUITE(cpp_screen_suite);

// Setup function for the test suite
FOSSIL_SETUP(cpp_screen_suite) {
    // Setup code here
}

// Teardown function for the test suite
FOSSIL_TEARDOWN(cpp_screen_suite) {
    // Teardown code here
}

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Cases
// * * * * * * * * * * * * * * * * * * * * * * * *
// The test cases below are provided as samples, inspired
// by the Meson build system's approach of using test cases
// as samples for library usage.
// * * * * * * * * * * * * * * * * * * * * * * * *

// Test: Clearing the back buffer fills every cell without changing the front.
FOSSIL_TEST(cpp_test_screen_clear) {
    fossil::fi::Terminal terminal;
    fossil::fi::Screen screen(terminal);
    fossil_fi_cell_t fill{};
    fill.codepoint = 'X';
    fill.style.fg = FOSSIL_FI_COLOR_RED;
    fill.style.bg = FOSSIL_FI_COLOR_BLUE;
    fill.style.attrs = FOSSIL_FI_ATTR_BOLD;
    fossil_fi_screen_t *handle = screen.handle();
    fossil_fi_cell_t front_before = handle->front[0];

    screen.clear(&fill);

    for (int i = 0; i < screen.rows() * screen.cols(); ++i) {
        ASSUME_ITS_EQUAL_U32(handle->back[i].codepoint, 'X');
        ASSUME_ITS_EQUAL_U32(handle->back[i].style.fg, fill.style.fg);
        ASSUME_ITS_EQUAL_U32(handle->back[i].style.bg, fill.style.bg);
        ASSUME_ITS_EQUAL_U32(handle->back[i].style.attrs, fill.style.attrs);
    }
    ASSUME_ITS_EQUAL_U32(handle->front[0].codepoint, front_before.codepoint);
    ASSUME_ITS_EQUAL_U32(handle->front[0].style.fg, front_before.style.fg);
    ASSUME_ITS_EQUAL_U32(handle->front[0].style.bg, front_before.style.bg);
    ASSUME_ITS_EQUAL_U32(handle->front[0].style.attrs, front_before.style.attrs);
}

// Test: Putting a cell updates the requested back-buffer position.
FOSSIL_TEST(cpp_test_screen_put) {
    fossil::fi::Terminal terminal;
    fossil::fi::Screen screen(terminal);
    fossil_fi_cell_t cell{};
    cell.codepoint = 'A';
    cell.style.fg = FOSSIL_FI_COLOR_GREEN;
    cell.style.bg = FOSSIL_FI_COLOR_DEFAULT;
    cell.style.attrs = FOSSIL_FI_ATTR_BOLD;

    screen.put(0, 0, cell);

    ASSUME_ITS_EQUAL_U32(screen.handle()->back[0].codepoint, 'A');
    ASSUME_ITS_EQUAL_U32(screen.handle()->back[0].style.fg, FOSSIL_FI_COLOR_GREEN);
    ASSUME_ITS_EQUAL_U32(screen.handle()->back[0].style.attrs, FOSSIL_FI_ATTR_BOLD);
}

// Test: Out-of-bounds positions do not modify the back buffer.
FOSSIL_TEST(cpp_test_screen_put_bounds) {
    fossil::fi::Terminal terminal;
    fossil::fi::Screen screen(terminal);
    fossil_fi_cell_t cell{};
    cell.codepoint = 'B';
    cell.style.fg = FOSSIL_FI_COLOR_DEFAULT;
    cell.style.bg = FOSSIL_FI_COLOR_DEFAULT;
    cell.style.attrs = 0;
    fossil_fi_screen_t *handle = screen.handle();
    fossil_fi_cell_t original = handle->back[0];

    screen.put(-1, 0, cell);
    screen.put(screen.rows(), 0, cell);
    screen.put(0, screen.cols(), cell);

    ASSUME_ITS_EQUAL_U32(handle->back[0].codepoint, original.codepoint);
    ASSUME_ITS_EQUAL_U32(handle->back[0].style.fg, original.style.fg);
    ASSUME_ITS_EQUAL_U32(handle->back[0].style.bg, original.style.bg);
    ASSUME_ITS_EQUAL_U32(handle->back[0].style.attrs, original.style.attrs);
}

// Test: Writing a string stores each character and applies its style.
FOSSIL_TEST(cpp_test_screen_puts) {
    fossil::fi::Terminal terminal;
    fossil::fi::Screen screen(terminal);
    fossil::fi::Style style;

    screen.puts(0, 0, "Hi!", style);

    ASSUME_ITS_EQUAL_U32(screen.handle()->back[0].codepoint, 'H');
    if (screen.cols() > 1) {
        ASSUME_ITS_EQUAL_U32(screen.handle()->back[1].codepoint, 'i');
        ASSUME_ITS_EQUAL_U32(screen.handle()->back[1].style.fg, style.handle()->fg);
        ASSUME_ITS_EQUAL_U32(screen.handle()->back[1].style.attrs, style.handle()->attrs);
    }
    if (screen.cols() > 2) {
        ASSUME_ITS_EQUAL_U32(screen.handle()->back[2].codepoint, '!');
    }
}

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Pool
// * * * * * * * * * * * * * * * * * * * * * * * *
FOSSIL_TEST_GROUP(cpp_screen_tests) {
    FOSSIL_ADD_TEST(cpp_screen_suite, cpp_test_screen_clear);
    FOSSIL_ADD_TEST(cpp_screen_suite, cpp_test_screen_put);
    FOSSIL_ADD_TEST(cpp_screen_suite, cpp_test_screen_put_bounds);
    FOSSIL_ADD_TEST(cpp_screen_suite, cpp_test_screen_puts);

    FOSSIL_ADD_SUITE(cpp_screen_suite);
}
