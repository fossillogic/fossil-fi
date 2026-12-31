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
FOSSIL_SUITE(cpp_widget_suite);

// Setup function for the test suite
FOSSIL_SETUP(cpp_widget_suite) {
    // Setup code here
}

// Teardown function for the test suite
FOSSIL_TEARDOWN(cpp_widget_suite) {
    // Teardown code here
}

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Cases
// * * * * * * * * * * * * * * * * * * * * * * * *
// The test cases below are provided as samples, inspired
// by the Meson build system's approach of using test cases
// as samples for library usage.
// * * * * * * * * * * * * * * * * * * * * * * * *

// Test: Creating a label stores its type, position, and text
FOSSIL_TEST(cpp_test_widget_label_create) {
    fossil_fi_widget_t widget;
    int32_t result = fossil::fi::Widget::label(widget, 2, 3, "sample");

    ASSUME_ITS_TRUE(result == 0);
    ASSUME_ITS_TRUE(widget.type == FOSSIL_FI_WIDGET_LABEL);
    ASSUME_ITS_TRUE(widget.x == 2 && widget.y == 3);
    ASSUME_ITS_TRUE(widget.data.label.text != NULL);
    ASSUME_ITS_TRUE(strcmp(widget.data.label.text, "sample") == 0);

    fossil::fi::Widget::destroy(widget);
}

// Test: Creating a button stores its type, position, width, and text
FOSSIL_TEST(cpp_test_widget_button_create) {
    fossil_fi_widget_t widget;
    int32_t result = fossil::fi::Widget::button(widget, 4, 5, 12, "submit");

    ASSUME_ITS_TRUE(result == 0);
    ASSUME_ITS_TRUE(widget.type == FOSSIL_FI_WIDGET_BUTTON);
    ASSUME_ITS_TRUE(widget.x == 4 && widget.y == 5);
    ASSUME_ITS_TRUE(widget.width == 12);
    ASSUME_ITS_TRUE(widget.data.button.text != NULL);
    ASSUME_ITS_TRUE(strcmp(widget.data.button.text, "submit") == 0);

    fossil::fi::Widget::destroy(widget);
}

// Test: Creating a progress widget stores its range and geometry
FOSSIL_TEST(cpp_test_widget_progress_create) {
    fossil_fi_widget_t widget;
    int32_t result = fossil::fi::Widget::progress(widget, 1, 2, 20, 100);

    ASSUME_ITS_TRUE(result == 0);
    ASSUME_ITS_TRUE(widget.type == FOSSIL_FI_WIDGET_PROGRESS);
    ASSUME_ITS_TRUE(widget.x == 1 && widget.y == 2);
    ASSUME_ITS_TRUE(widget.width == 20);
    ASSUME_ITS_TRUE(widget.data.progress.max == 100);

    fossil::fi::Widget::destroy(widget);
}

// Test: Drawing a widget onto a window's content screen
FOSSIL_TEST(cpp_test_widget_draw) {
    fossil_fi_widget_t widget;
    fossil_fi_window_t window;
    ASSUME_ITS_TRUE(fossil::fi::Widget::label(widget, 1, 1, "label") == 0);
    ASSUME_ITS_TRUE(fossil_fi_window_create(&window, 0, 0, 12, 6, NULL, false) == 0);

    fossil_fi_widget_draw(&widget, fossil_fi_window_content(&window));

    fossil::fi::Widget::destroy(widget);
    fossil_fi_window_destroy(&window);
}

// Test: Creating the additional widget types exposed by the C++ wrapper
FOSSIL_TEST(cpp_test_widget_additional_create) {
    fossil_fi_widget_t widget;

    ASSUME_ITS_TRUE(fossil::fi::Widget::textbox(widget, 1, 1, 20, 5,
                                                std::string("text"), true) == 0);
    ASSUME_ITS_TRUE(widget.type == FOSSIL_FI_WIDGET_TEXTBOX);
    fossil::fi::Widget::destroy(widget);

    ASSUME_ITS_TRUE(fossil::fi::Widget::scrollbar(
        widget, 1, 1, 1, 8, static_cast<fossil_fi_scrollbar_orientation_t>(0), 10, 3) == 0);
    ASSUME_ITS_TRUE(widget.type == FOSSIL_FI_WIDGET_SCROLLBAR);
    fossil::fi::Widget::destroy(widget);

    ASSUME_ITS_TRUE(fossil::fi::Widget::dialog(
        widget, 1, 1, 24, 8, std::string("Title"), std::string("Message"),
        static_cast<fossil_fi_dialog_buttons_t>(0), true) == 0);
    ASSUME_ITS_TRUE(widget.type == FOSSIL_FI_WIDGET_DIALOG);
    char* options[] = {const_cast<char*>("OK")};
    ASSUME_ITS_TRUE(fossil::fi::Widget::dialog_set_options(widget, options, 1) == 0);
    fossil::fi::Widget::destroy(widget);

    char* headers[] = {const_cast<char*>("Name")};
    char value[] = "item";
    char* row[] = {value};
    char** rows[] = {row};
    ASSUME_ITS_TRUE(fossil::fi::Widget::table(widget, 1, 1, 20, 6,
                                               headers, rows, 1, 1) == 0);
    ASSUME_ITS_TRUE(widget.type == FOSSIL_FI_WIDGET_TABLE);
    fossil::fi::Widget::destroy(widget);

    char* labels[] = {const_cast<char*>("One"), const_cast<char*>("Two")};
    ASSUME_ITS_TRUE(fossil::fi::Widget::radio(widget, 1, 1, labels, 2, 0) == 0);
    ASSUME_ITS_TRUE(widget.type == FOSSIL_FI_WIDGET_RADIO);
    fossil::fi::Widget::destroy(widget);

    ASSUME_ITS_TRUE(fossil::fi::Widget::slider(widget, 1, 1, 16, 0, 100, 25, 5, true) == 0);
    ASSUME_ITS_TRUE(widget.type == FOSSIL_FI_WIDGET_SLIDER);
    fossil::fi::Widget::destroy(widget);

    ASSUME_ITS_TRUE(fossil::fi::Widget::statusbar(widget, 1, 1, 24,
                                                  std::string("Ready")) == 0);
    ASSUME_ITS_TRUE(widget.type == FOSSIL_FI_WIDGET_STATUSBAR);
    fossil::fi::Widget::destroy(widget);

    char* items[] = {const_cast<char*>("Open"), const_cast<char*>("Save")};
    ASSUME_ITS_TRUE(fossil::fi::Widget::toolbar(widget, 1, 1, 24, items, 2, 0) == 0);
    ASSUME_ITS_TRUE(widget.type == FOSSIL_FI_WIDGET_TOOLBAR);
    fossil::fi::Widget::destroy(widget);

    char* titles[] = {const_cast<char*>("First"), const_cast<char*>("Second")};
    ASSUME_ITS_TRUE(fossil::fi::Widget::tabs(widget, 1, 1, 24, 8, titles, 2, 0) == 0);
    ASSUME_ITS_TRUE(widget.type == FOSSIL_FI_WIDGET_TABS);
    fossil::fi::Widget::destroy(widget);

    ASSUME_ITS_TRUE(fossil::fi::Widget::gauge(widget, 1, 1, 16, 100, false) == 0);
    ASSUME_ITS_TRUE(widget.type == FOSSIL_FI_WIDGET_GAUGE);
    fossil::fi::Widget::destroy(widget);

    ASSUME_ITS_TRUE(fossil::fi::Widget::spinner(widget, 1, 1) == 0);
    ASSUME_ITS_TRUE(widget.type == FOSSIL_FI_WIDGET_SPINNER);
    fossil::fi::Widget::destroy(widget);
}

// Test: Prompt and console widgets can be created and console text appended
FOSSIL_TEST(cpp_test_widget_prompt_console) {
    fossil_fi_widget_t widget;

    ASSUME_ITS_TRUE(fossil::fi::Widget::prompt(widget, 1, 1, 24, 6,
                                               std::string("Enter name"),
                                               std::string("guest"), false) == 0);
    ASSUME_ITS_TRUE(widget.type == FOSSIL_FI_WIDGET_PROMPT);
    fossil::fi::Widget::destroy(widget);

    ASSUME_ITS_TRUE(fossil::fi::Widget::console(widget, 1, 1, 30, 8, 32, true) == 0);
    ASSUME_ITS_TRUE(widget.type == FOSSIL_FI_WIDGET_CONSOLE);
    ASSUME_ITS_TRUE(fossil::fi::Widget::console_append(widget, std::string("ready")) == 0);
    fossil::fi::Widget::destroy(widget);
}

// Test: A notification can be created and updated
FOSSIL_TEST(cpp_test_widget_notification) {
    fossil_fi_widget_t widget;

    ASSUME_ITS_TRUE(fossil::fi::Widget::notify(widget, 1, 1, 24,
                                               "Notice", "Message", 1000.0f, true) == 0);
    ASSUME_ITS_TRUE(widget.type == FOSSIL_FI_WIDGET_NOTIFY);
    ASSUME_ITS_TRUE(fossil::fi::Widget::notify_update(widget, 1.0f));
    fossil::fi::Widget::destroy(widget);
}

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Pool
// * * * * * * * * * * * * * * * * * * * * * * * *
FOSSIL_TEST_GROUP(cpp_widget_tests) {
    FOSSIL_ADD_TEST(cpp_widget_suite, cpp_test_widget_label_create);
    FOSSIL_ADD_TEST(cpp_widget_suite, cpp_test_widget_button_create);
    FOSSIL_ADD_TEST(cpp_widget_suite, cpp_test_widget_progress_create);
    FOSSIL_ADD_TEST(cpp_widget_suite, cpp_test_widget_draw);
    FOSSIL_ADD_TEST(cpp_widget_suite, cpp_test_widget_additional_create);
    FOSSIL_ADD_TEST(cpp_widget_suite, cpp_test_widget_prompt_console);
    FOSSIL_ADD_TEST(cpp_widget_suite, cpp_test_widget_notification);

    FOSSIL_ADD_SUITE(cpp_widget_suite);
}
