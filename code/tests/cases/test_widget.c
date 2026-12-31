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
FOSSIL_SUITE(c_widget_suite);

// Setup function for the test suite
FOSSIL_SETUP(c_widget_suite) {
    // Setup code here
}

// Teardown function for the test suite
FOSSIL_TEARDOWN(c_widget_suite) {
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
FOSSIL_TEST(c_test_widget_label_create) {
    fossil_fi_widget_t widget;
    int32_t result = fossil_fi_widget_label_create(&widget, 2, 3, "sample");

    ASSUME_ITS_TRUE(result == 0);
    ASSUME_ITS_TRUE(widget.type == FOSSIL_FI_WIDGET_LABEL);
    ASSUME_ITS_TRUE(widget.x == 2 && widget.y == 3);
    ASSUME_ITS_TRUE(widget.data.label.text != NULL);
    ASSUME_ITS_TRUE(strcmp(widget.data.label.text, "sample") == 0);

    fossil_fi_widget_destroy(&widget);
}

// Test: Creating a button stores its type, position, width, and text
FOSSIL_TEST(c_test_widget_button_create) {
    fossil_fi_widget_t widget;
    int32_t result = fossil_fi_widget_button_create(&widget, 4, 5, 12, "submit");

    ASSUME_ITS_TRUE(result == 0);
    ASSUME_ITS_TRUE(widget.type == FOSSIL_FI_WIDGET_BUTTON);
    ASSUME_ITS_TRUE(widget.x == 4 && widget.y == 5);
    ASSUME_ITS_TRUE(widget.width == 12);
    ASSUME_ITS_TRUE(widget.data.button.text != NULL);
    ASSUME_ITS_TRUE(strcmp(widget.data.button.text, "submit") == 0);

    fossil_fi_widget_destroy(&widget);
}

// Test: Creating a progress widget stores its range and geometry
FOSSIL_TEST(c_test_widget_progress_create) {
    fossil_fi_widget_t widget;
    int32_t result = fossil_fi_widget_progress_create(&widget, 1, 2, 20, 100);

    ASSUME_ITS_TRUE(result == 0);
    ASSUME_ITS_TRUE(widget.type == FOSSIL_FI_WIDGET_PROGRESS);
    ASSUME_ITS_TRUE(widget.x == 1 && widget.y == 2);
    ASSUME_ITS_TRUE(widget.width == 20);
    ASSUME_ITS_TRUE(widget.data.progress.max == 100);

    fossil_fi_widget_destroy(&widget);
}

// Test: Drawing a widget onto a window's content screen
FOSSIL_TEST(c_test_widget_draw) {
    fossil_fi_widget_t widget;
    fossil_fi_window_t window;
    ASSUME_ITS_TRUE(fossil_fi_widget_label_create(&widget, 1, 1, "label") == 0);
    ASSUME_ITS_TRUE(fossil_fi_window_create(&window, 0, 0, 12, 6, NULL, false) == 0);

    fossil_fi_widget_draw(&widget, fossil_fi_window_content(&window));

    fossil_fi_widget_destroy(&widget);
    fossil_fi_window_destroy(&window);
}

// Test: Creating a text box owns its initial text and wraps configuration
FOSSIL_TEST(c_test_widget_textbox_create) {
    fossil_fi_widget_t widget;
    ASSUME_ITS_TRUE(fossil_fi_widget_textbox_create(&widget, 2, 3, 20, 5, "hello", true) == 0);
    ASSUME_ITS_TRUE(widget.type == FOSSIL_FI_WIDGET_TEXTBOX);
    ASSUME_ITS_TRUE(widget.x == 2 && widget.y == 3);
    ASSUME_ITS_TRUE(widget.width == 20 && widget.height == 5);
    ASSUME_ITS_TRUE(widget.data.textbox.word_wrap == true);
    ASSUME_ITS_TRUE(widget.data.textbox.buffer != NULL);
    ASSUME_ITS_TRUE(strcmp(widget.data.textbox.buffer, "hello") == 0);
    fossil_fi_widget_destroy(&widget);
}

// Test: Creating a scrollbar stores orientation, range, and viewport
FOSSIL_TEST(c_test_widget_scrollbar_create) {
    fossil_fi_widget_t widget;
    ASSUME_ITS_TRUE(fossil_fi_widget_scrollbar_create(&widget, 1, 2, 1, 8,
                                                      FOSSIL_FI_SCROLLBAR_VERTICAL,
                                                      100, 20) == 0);
    ASSUME_ITS_TRUE(widget.type == FOSSIL_FI_WIDGET_SCROLLBAR);
    ASSUME_ITS_TRUE(widget.data.scrollbar.orientation == FOSSIL_FI_SCROLLBAR_VERTICAL);
    ASSUME_ITS_TRUE(widget.data.scrollbar.max == 100);
    ASSUME_ITS_TRUE(widget.data.scrollbar.viewport == 20);
    fossil_fi_widget_destroy(&widget);
}

// Test: Creating a dialog owns title and message and stores its button set
FOSSIL_TEST(c_test_widget_dialog_create) {
    fossil_fi_widget_t widget;
    ASSUME_ITS_TRUE(fossil_fi_widget_dialog_create(&widget, 2, 2, 30, 8,
                                                   "Confirm", "Continue?",
                                                   FOSSIL_FI_DIALOG_YES_NO_CANCEL,
                                                   true) == 0);
    ASSUME_ITS_TRUE(widget.type == FOSSIL_FI_WIDGET_DIALOG);
    ASSUME_ITS_TRUE(strcmp(widget.data.dialog.title, "Confirm") == 0);
    ASSUME_ITS_TRUE(strcmp(widget.data.dialog.message, "Continue?") == 0);
    ASSUME_ITS_TRUE(widget.data.dialog.buttons == FOSSIL_FI_DIALOG_YES_NO_CANCEL);
    ASSUME_ITS_TRUE(widget.data.dialog.modal == true);
    ASSUME_ITS_TRUE(fossil_fi_widget_dialog_set_options(&widget, NULL, 0) == 0);
    fossil_fi_widget_destroy(&widget);
}

// Test: Dialog custom options remain caller-owned and are retained by reference
FOSSIL_TEST(c_test_widget_dialog_set_options) {
    fossil_fi_widget_t widget;
    char *options[] = {"Retry", "Skip", "Abort"};
    ASSUME_ITS_TRUE(fossil_fi_widget_dialog_create(&widget, 0, 0, 20, 6,
                                                   "Error", "Choose action",
                                                   FOSSIL_FI_DIALOG_OK_CANCEL,
                                                   true) == 0);
    ASSUME_ITS_TRUE(fossil_fi_widget_dialog_set_options(&widget, options, 3) == 0);
    ASSUME_ITS_TRUE(widget.data.dialog.custom_count == 3);
    ASSUME_ITS_TRUE(widget.data.dialog.custom_labels == options);
    ASSUME_ITS_TRUE(strcmp(widget.data.dialog.custom_labels[1], "Skip") == 0);
    fossil_fi_widget_destroy(&widget);
}

// Test: Creating a table stores caller-owned headers and rows
FOSSIL_TEST(c_test_widget_table_create) {
    fossil_fi_widget_t widget;
    char *headers[] = {"Name", "Score"};
    char *row[] = {"Ada", "10"};
    char **rows[] = {row};

    ASSUME_ITS_TRUE(fossil_fi_widget_table_create(&widget, 1, 1, 30, 8,
                                                  headers, rows, 2, 1) == 0);
    ASSUME_ITS_TRUE(widget.type == FOSSIL_FI_WIDGET_TABLE);
    ASSUME_ITS_TRUE(widget.data.table.column_count == 2);
    ASSUME_ITS_TRUE(widget.data.table.row_count == 1);
    ASSUME_ITS_TRUE(widget.data.table.headers == headers);
    ASSUME_ITS_TRUE(strcmp(widget.data.table.rows[0][0], "Ada") == 0);
    fossil_fi_widget_destroy(&widget);
}

// Test: Creating a radio group stores caller-owned labels and selection
FOSSIL_TEST(c_test_widget_radio_create) {
    fossil_fi_widget_t widget;
    char *labels[] = {"One", "Two", "Three"};
    ASSUME_ITS_TRUE(fossil_fi_widget_radio_create(&widget, 3, 4, labels, 3, 1) == 0);
    ASSUME_ITS_TRUE(widget.type == FOSSIL_FI_WIDGET_RADIO);
    ASSUME_ITS_TRUE(widget.data.radio.count == 3);
    ASSUME_ITS_TRUE(widget.data.radio.selected == 1);
    ASSUME_ITS_TRUE(widget.data.radio.labels == labels);
    fossil_fi_widget_destroy(&widget);
}

// Test: Creating a slider stores range, step, and mouse configuration
FOSSIL_TEST(c_test_widget_slider_create) {
    fossil_fi_widget_t widget;
    ASSUME_ITS_TRUE(fossil_fi_widget_slider_create(&widget, 2, 3, 24,
                                                   0, 100, 25, 5, true) == 0);
    ASSUME_ITS_TRUE(widget.type == FOSSIL_FI_WIDGET_SLIDER);
    ASSUME_ITS_TRUE(widget.data.slider.min == 0);
    ASSUME_ITS_TRUE(widget.data.slider.max == 100);
    ASSUME_ITS_TRUE(widget.data.slider.value == 25);
    ASSUME_ITS_TRUE(widget.data.slider.step == 5);
    ASSUME_ITS_TRUE(widget.data.slider.mouse_enabled == true);
    fossil_fi_widget_destroy(&widget);
}

// Test: Creating a status bar owns and stores status text
FOSSIL_TEST(c_test_widget_statusbar_create) {
    fossil_fi_widget_t widget;
    ASSUME_ITS_TRUE(fossil_fi_widget_statusbar_create(&widget, 0, 10, 40, "Ready") == 0);
    ASSUME_ITS_TRUE(widget.type == FOSSIL_FI_WIDGET_STATUSBAR);
    ASSUME_ITS_TRUE(widget.width == 40);
    ASSUME_ITS_TRUE(strcmp(widget.data.statusbar.text, "Ready") == 0);
    fossil_fi_widget_destroy(&widget);
}

// Test: Creating a toolbar stores caller-owned items and selection
FOSSIL_TEST(c_test_widget_toolbar_create) {
    fossil_fi_widget_t widget;
    char *items[] = {"New", "Open", "Save"};
    ASSUME_ITS_TRUE(fossil_fi_widget_toolbar_create(&widget, 0, 0, 32,
                                                    items, 3, 2) == 0);
    ASSUME_ITS_TRUE(widget.type == FOSSIL_FI_WIDGET_TOOLBAR);
    ASSUME_ITS_TRUE(widget.data.toolbar.count == 3);
    ASSUME_ITS_TRUE(widget.data.toolbar.selected == 2);
    ASSUME_ITS_TRUE(widget.data.toolbar.items == items);
    fossil_fi_widget_destroy(&widget);
}

// Test: Creating tabs stores caller-owned titles and selected tab
FOSSIL_TEST(c_test_widget_tabs_create) {
    fossil_fi_widget_t widget;
    char *titles[] = {"General", "Advanced"};
    ASSUME_ITS_TRUE(fossil_fi_widget_tabs_create(&widget, 2, 2, 30, 10,
                                                 titles, 2, 1) == 0);
    ASSUME_ITS_TRUE(widget.type == FOSSIL_FI_WIDGET_TABS);
    ASSUME_ITS_TRUE(widget.data.tabs.count == 2);
    ASSUME_ITS_TRUE(widget.data.tabs.selected == 1);
    ASSUME_ITS_TRUE(widget.data.tabs.titles == titles);
    fossil_fi_widget_destroy(&widget);
}

// Test: Creating a tree stores the caller-owned root node
FOSSIL_TEST(c_test_widget_tree_create) {
    fossil_fi_widget_t widget;
    fossil_fi_tree_node_t root = {"Root", true, false, NULL, NULL, 0};
    ASSUME_ITS_TRUE(fossil_fi_widget_tree_create(&widget, 1, 1, 20, 10, &root) == 0);
    ASSUME_ITS_TRUE(widget.type == FOSSIL_FI_WIDGET_TREE);
    ASSUME_ITS_TRUE(widget.data.tree.root == &root);
    ASSUME_ITS_TRUE(strcmp(widget.data.tree.root->text, "Root") == 0);
    fossil_fi_widget_destroy(&widget);
}

// Test: Creating a gauge stores range and indeterminate state
FOSSIL_TEST(c_test_widget_gauge_create) {
    fossil_fi_widget_t widget;
    ASSUME_ITS_TRUE(fossil_fi_widget_gauge_create(&widget, 3, 4, 18, 100, true) == 0);
    ASSUME_ITS_TRUE(widget.type == FOSSIL_FI_WIDGET_GAUGE);
    ASSUME_ITS_TRUE(widget.data.gauge.max == 100);
    ASSUME_ITS_TRUE(widget.data.gauge.indeterminate == true);
    fossil_fi_widget_destroy(&widget);
}

// Test: Creating a spinner initializes its animation frame
FOSSIL_TEST(c_test_widget_spinner_create) {
    fossil_fi_widget_t widget;
    ASSUME_ITS_TRUE(fossil_fi_widget_spinner_create(&widget, 5, 6) == 0);
    ASSUME_ITS_TRUE(widget.type == FOSSIL_FI_WIDGET_SPINNER);
    ASSUME_ITS_TRUE(widget.x == 5 && widget.y == 6);
    ASSUME_ITS_TRUE(widget.data.spinner.frame == 0);
    fossil_fi_widget_destroy(&widget);
}

// Test: Creating a prompt owns message and default input text
FOSSIL_TEST(c_test_widget_prompt_create) {
    fossil_fi_widget_t widget;
    ASSUME_ITS_TRUE(fossil_fi_widget_prompt_create(&widget, 2, 2, 30, 8,
                                                   "Name:", "Ada", true) == 0);
    ASSUME_ITS_TRUE(widget.type == FOSSIL_FI_WIDGET_PROMPT);
    ASSUME_ITS_TRUE(strcmp(widget.data.prompt.message, "Name:") == 0);
    ASSUME_ITS_TRUE(strcmp(widget.data.prompt.buffer, "Ada") == 0);
    ASSUME_ITS_TRUE(widget.data.prompt.password == true);
    fossil_fi_widget_destroy(&widget);
}

// Test: Creating a console initializes ring storage and appends copied lines
FOSSIL_TEST(c_test_widget_console_create_append) {
    fossil_fi_widget_t widget;
    ASSUME_ITS_TRUE(fossil_fi_widget_console_create(&widget, 1, 1, 40, 12, 20, true) == 0);
    ASSUME_ITS_TRUE(widget.type == FOSSIL_FI_WIDGET_CONSOLE);
    ASSUME_ITS_TRUE(widget.data.console.capacity == 20);
    ASSUME_ITS_TRUE(widget.data.console.show_input == true);
    ASSUME_ITS_TRUE(fossil_fi_widget_console_append(&widget, "started") == 0);
    ASSUME_ITS_TRUE(widget.data.console.count == 1);
    fossil_fi_widget_destroy(&widget);
}

// Test: Creating a notification owns text and tracks lifetime
FOSSIL_TEST(c_test_widget_notify_create_update) {
    fossil_fi_widget_t widget;
    ASSUME_ITS_TRUE(fossil_fi_widget_notify_create(&widget, 10, 2, 25,
                                                   "Notice", "Saved", 10.0f,
                                                   true) == 0);
    ASSUME_ITS_TRUE(widget.type == FOSSIL_FI_WIDGET_NOTIFY);
    ASSUME_ITS_TRUE(strcmp(widget.data.notify.title, "Notice") == 0);
    ASSUME_ITS_TRUE(strcmp(widget.data.notify.message, "Saved") == 0);
    ASSUME_ITS_TRUE(widget.data.notify.dismissible == true);
    ASSUME_ITS_TRUE(fossil_fi_widget_notify_update(&widget, 20.0f) == false);
    fossil_fi_widget_destroy(&widget);
}

// Test: Extended frame drawing accepts all widget geometry and frame styles
FOSSIL_TEST(c_test_widget_draw_frame_ex) {
    fossil_fi_widget_t widget;
    fossil_fi_window_t window;
    ASSUME_ITS_TRUE(fossil_fi_widget_label_create(&widget, 1, 1, "frame") == 0);
    ASSUME_ITS_TRUE(fossil_fi_window_create(&window, 0, 0, 20, 8, NULL, false) == 0);

    fossil_fi_widget_draw_frame_ex(fossil_fi_window_content(&window), &widget,
                                   &widget.style, FOSSIL_FI_FRAME_ROUNDED, true);

    fossil_fi_widget_destroy(&widget);
    fossil_fi_window_destroy(&window);
}

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Pool
// * * * * * * * * * * * * * * * * * * * * * * * *
FOSSIL_TEST_GROUP(c_widget_tests) {
    FOSSIL_ADD_TEST(c_widget_suite, c_test_widget_label_create);
    FOSSIL_ADD_TEST(c_widget_suite, c_test_widget_button_create);
    FOSSIL_ADD_TEST(c_widget_suite, c_test_widget_progress_create);
    FOSSIL_ADD_TEST(c_widget_suite, c_test_widget_draw);
    FOSSIL_ADD_TEST(c_widget_suite, c_test_widget_textbox_create);
    FOSSIL_ADD_TEST(c_widget_suite, c_test_widget_scrollbar_create);
    FOSSIL_ADD_TEST(c_widget_suite, c_test_widget_dialog_create);
    FOSSIL_ADD_TEST(c_widget_suite, c_test_widget_dialog_set_options);
    FOSSIL_ADD_TEST(c_widget_suite, c_test_widget_table_create);
    FOSSIL_ADD_TEST(c_widget_suite, c_test_widget_radio_create);
    FOSSIL_ADD_TEST(c_widget_suite, c_test_widget_slider_create);
    FOSSIL_ADD_TEST(c_widget_suite, c_test_widget_statusbar_create);
    FOSSIL_ADD_TEST(c_widget_suite, c_test_widget_toolbar_create);
    FOSSIL_ADD_TEST(c_widget_suite, c_test_widget_tabs_create);
    FOSSIL_ADD_TEST(c_widget_suite, c_test_widget_tree_create);
    FOSSIL_ADD_TEST(c_widget_suite, c_test_widget_gauge_create);
    FOSSIL_ADD_TEST(c_widget_suite, c_test_widget_spinner_create);
    FOSSIL_ADD_TEST(c_widget_suite, c_test_widget_prompt_create);
    FOSSIL_ADD_TEST(c_widget_suite, c_test_widget_console_create_append);
    FOSSIL_ADD_TEST(c_widget_suite, c_test_widget_notify_create_update);
    FOSSIL_ADD_TEST(c_widget_suite, c_test_widget_draw_frame_ex);

    FOSSIL_ADD_SUITE(c_widget_suite);
}
