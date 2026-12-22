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
FOSSIL_SUITE(c_style_suite);

// Setup function for the test suite
FOSSIL_SETUP(c_style_suite) {
    // Setup code here
}

// Teardown function for the test suite
FOSSIL_TEARDOWN(c_style_suite) {
    // Teardown code here
}

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Cases
// * * * * * * * * * * * * * * * * * * * * * * * *
// The test cases below are provided as samples, inspired
// by the Meson build system's approach of using test cases
// as samples for library usage.
// * * * * * * * * * * * * * * * * * * * * * * * *

// Test: Resetting a style restores terminal defaults
FOSSIL_TEST(c_test_style_reset) {
    fossil_fi_style_t style = {
        .fg = FOSSIL_FI_COLOR_RED,
        .bg = FOSSIL_FI_COLOR_BLUE,
        .attrs = FOSSIL_FI_ATTR_BOLD | FOSSIL_FI_ATTR_UNDERLINE
    };

    fossil_fi_style_reset(&style);

    ASSUME_ITS_EQUAL_I32(style.fg, FOSSIL_FI_COLOR_DEFAULT);
    ASSUME_ITS_EQUAL_I32(style.bg, FOSSIL_FI_COLOR_DEFAULT);
    ASSUME_ITS_EQUAL_I32(style.attrs, FOSSIL_FI_ATTR_NONE);
}

// Test: A style is converted to an ANSI sequence
FOSSIL_TEST(c_test_style_to_ansi) {
    fossil_fi_style_t style = {
        .fg = FOSSIL_FI_COLOR_RED,
        .bg = FOSSIL_FI_COLOR_BLUE,
        .attrs = FOSSIL_FI_ATTR_BOLD
    };
    char buffer[64] = {0};
    int32_t result = fossil_fi_style_to_ansi(&style, buffer, sizeof(buffer));

    ASSUME_ITS_MORE_THAN_I32(result, 0);
    ASSUME_ITS_LESS_THAN_SIZE((size_t)result, sizeof(buffer));
    ASSUME_ITS_EQUAL_CHAR(buffer[0], '\033');
    ASSUME_ITS_CSTR_CONTAINS(buffer, "31");
    ASSUME_ITS_CSTR_CONTAINS(buffer, "44");
}

// Test: Markup parsing populates colour and attribute fields
FOSSIL_TEST(c_test_style_parse_markup) {
    fossil_fi_style_t style;
    const char *markup = "{red,bold}";
    int32_t result = fossil_fi_style_parse_markup(markup, &style);

    ASSUME_ITS_EQUAL_I32(result, (int32_t)strlen(markup));
    ASSUME_ITS_EQUAL_I32(style.fg, FOSSIL_FI_COLOR_RED);
    ASSUME_ITS_BIT_SET(style.attrs, FOSSIL_FI_ATTR_BOLD);
}

// Test: Compatibility helpers accept colour, background, and attribute names
FOSSIL_TEST(c_test_style_apply_helpers) {
    int32_t color_enabled = FOSSIL_FI_COLOR_ENABLE;
    int32_t style_enabled = FOSSIL_FI_STYLE_ENABLE;

    FOSSIL_FI_COLOR_ENABLE = 0;
    FOSSIL_FI_STYLE_ENABLE = 0;
    fossil_fi_style_apply_color("red");
    fossil_fi_style_apply_bg("blue");
    fossil_fi_style_apply_attr("bold");
    FOSSIL_FI_COLOR_ENABLE = color_enabled;
    FOSSIL_FI_STYLE_ENABLE = style_enabled;

    ASSUME_ITS_EQUAL_I32(FOSSIL_FI_COLOR_ENABLE, color_enabled);
    ASSUME_ITS_EQUAL_I32(FOSSIL_FI_STYLE_ENABLE, style_enabled);
}

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Pool
// * * * * * * * * * * * * * * * * * * * * * * * *
FOSSIL_TEST_GROUP(c_style_tests) {
    FOSSIL_ADD_TEST(c_style_suite, c_test_style_reset);
    FOSSIL_ADD_TEST(c_style_suite, c_test_style_to_ansi);
    FOSSIL_ADD_TEST(c_style_suite, c_test_style_parse_markup);
    FOSSIL_ADD_TEST(c_style_suite, c_test_style_apply_helpers);

    FOSSIL_ADD_SUITE(c_style_suite);
}
