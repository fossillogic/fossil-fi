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
FOSSIL_SUITE(c_screen_suite);

// Setup function for the test suite
FOSSIL_SETUP(c_screen_suite) {
    // Setup code here
}

// Teardown function for the test suite
FOSSIL_TEARDOWN(c_screen_suite) {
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
FOSSIL_TEST(c_test_screen_clear) {
    fossil_fi_cell_t front[2];
    fossil_fi_cell_t back[2];
    fossil_fi_screen_t screen = {0};
    fossil_fi_cell_t fill = {
        'X',
                { .fg = FOSSIL_FI_COLOR_RED, .bg = FOSSIL_FI_COLOR_BLUE,
                    .attrs = FOSSIL_FI_ATTR_BOLD }
    };

    memset(front, 0, sizeof(front));
    memset(back, 0, sizeof(back));
    screen.rows = 1;
    screen.cols = 2;
    screen.front = front;
    screen.back = back;

    fossil_fi_screen_clear(&screen, &fill);

    ASSUME_ITS_EQUAL_U32(back[0].codepoint, 'X');
    ASSUME_ITS_EQUAL_U32(back[1].codepoint, 'X');
    ASSUME_ITS_EQUAL_I32(back[0].style.fg, fill.style.fg);
    ASSUME_ITS_EQUAL_I32(back[1].style.attrs, fill.style.attrs);
    ASSUME_ITS_ZERO_MEMORY(front, sizeof(front));
}

// Test: Putting a cell updates the requested back-buffer position.
FOSSIL_TEST(c_test_screen_put) {
    fossil_fi_cell_t back[4] = {0};
    fossil_fi_screen_t screen = {0};
    fossil_fi_cell_t cell = {
        'A',
                { .fg = FOSSIL_FI_COLOR_GREEN, .bg = FOSSIL_FI_COLOR_DEFAULT,
                    .attrs = FOSSIL_FI_ATTR_BOLD }
    };

    screen.rows = 2;
    screen.cols = 2;
    screen.back = back;

    fossil_fi_screen_put(&screen, 1, 0, &cell);

    ASSUME_ITS_EQUAL_U32(back[2].codepoint, 'A');
    ASSUME_ITS_EQUAL_I32(back[2].style.fg, FOSSIL_FI_COLOR_GREEN);
    ASSUME_ITS_EQUAL_I32(back[2].style.attrs, FOSSIL_FI_ATTR_BOLD);
}

// Test: Out-of-bounds positions do not modify the back buffer.
FOSSIL_TEST(c_test_screen_put_bounds) {
    fossil_fi_cell_t back[1] = {0};
    fossil_fi_screen_t screen = {0};
    fossil_fi_cell_t cell = { 'B', {0} };

    screen.rows = 1;
    screen.cols = 1;
    screen.back = back;

    fossil_fi_screen_put(&screen, -1, 0, &cell);
    fossil_fi_screen_put(&screen, 0, 1, &cell);

    ASSUME_ITS_ZERO_MEMORY(back, sizeof(back));
}

// Test: Writing a string stores each character and applies its style.
FOSSIL_TEST(c_test_screen_puts) {
    fossil_fi_cell_t back[3] = {0};
    fossil_fi_screen_t screen = {0};
    fossil_fi_style_t style = {
        .fg = FOSSIL_FI_COLOR_CYAN,
        .bg = FOSSIL_FI_COLOR_DEFAULT,
        .attrs = FOSSIL_FI_ATTR_UNDERLINE
    };

    screen.rows = 1;
    screen.cols = 3;
    screen.back = back;

    fossil_fi_screen_puts(&screen, 0, 0, "Hi!", &style);

    ASSUME_ITS_EQUAL_U32(back[0].codepoint, 'H');
    ASSUME_ITS_EQUAL_U32(back[1].codepoint, 'i');
    ASSUME_ITS_EQUAL_U32(back[2].codepoint, '!');
    ASSUME_ITS_EQUAL_I32(back[1].style.fg, style.fg);
    ASSUME_ITS_EQUAL_I32(back[1].style.attrs, style.attrs);
}

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Pool
// * * * * * * * * * * * * * * * * * * * * * * * *
FOSSIL_TEST_GROUP(c_screen_tests) {
    FOSSIL_ADD_TEST(c_screen_suite, c_test_screen_clear);
    FOSSIL_ADD_TEST(c_screen_suite, c_test_screen_put);
    FOSSIL_ADD_TEST(c_screen_suite, c_test_screen_put_bounds);
    FOSSIL_ADD_TEST(c_screen_suite, c_test_screen_puts);

    FOSSIL_ADD_SUITE(c_screen_suite);
}
