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

static int completion_count = 0;

static void test_animation_complete(fossil_fi_animation_t *animation, void *context) {
    (void)animation;
    ++(*static_cast<int *>(context));
}

// Define the test suite and add test cases
FOSSIL_SUITE(cpp_animation_suite);

// Setup function for the test suite
FOSSIL_SETUP(cpp_animation_suite) {
    // Setup code here
}

// Teardown function for the test suite
FOSSIL_TEARDOWN(cpp_animation_suite) {
    // Teardown code here
}

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Cases
// * * * * * * * * * * * * * * * * * * * * * * * *
// The test cases below are provided as samples, inspired
// by the Meson build system's approach of using test cases
// as samples for library usage.
// * * * * * * * * * * * * * * * * * * * * * * * *

// Test: C++ Animation wrapper exposes configuration, lifecycle, and handles.
FOSSIL_TEST(cpp_test_animation_wrapper) {
    fossil::fi::Animation anim;

    ASSUME_ITS_EQUAL_I32(anim.configure(0.0f, 100.0f, 100.0f, FOSSIL_FI_EASE_LINEAR), 0);
    ASSUME_ITS_EQUAL_PTR(anim.handle(), anim.handle());
    ASSUME_ITS_EQUAL_I32(anim.handle()->state, FOSSIL_FI_ANIM_IDLE);
    anim.start();
    ASSUME_ITS_EQUAL_I32(anim.is_running(), true);
    ASSUME_ITS_EQUAL_I32(anim.update(25.0f), true);
    ASSUME_ITS_EQUAL_I32((int32_t)anim.value(), 50);
    ASSUME_ITS_EQUAL_I32(anim.value_int(), 50);

    anim.pause();
    ASSUME_ITS_EQUAL_I32(anim.handle()->state, FOSSIL_FI_ANIM_PAUSED);
    anim.resume();
    ASSUME_ITS_EQUAL_I32(anim.is_running(), true);
    anim.update(75.0f);
    ASSUME_ITS_EQUAL_I32(anim.is_finished(), true);
    ASSUME_ITS_EQUAL_I32((int32_t)anim.value(), 100);
    ASSUME_ITS_EQUAL_PTR(static_cast<const fossil::fi::Animation&>(anim).handle(), anim.handle());

    anim.stop();
    ASSUME_ITS_EQUAL_I32(anim.handle()->state, FOSSIL_FI_ANIM_IDLE);
    ASSUME_ITS_EQUAL_I32((int32_t)anim.value(), 0);
}

// Test: C++ Animation wrapper forwards loop and completion configuration.
FOSSIL_TEST(cpp_test_animation_wrapper_options) {
    fossil::fi::Animation anim;

    completion_count = 0;
    ASSUME_ITS_EQUAL_I32(anim.configure(0.0f, 10.0f, 50.0f, FOSSIL_FI_EASE_LINEAR), 0);
    anim.set_complete(test_animation_complete, &completion_count);
    anim.set_loop(true);
    anim.start();
    anim.update(75.0f);

    ASSUME_ITS_EQUAL_I32(completion_count, 1);
    ASSUME_ITS_EQUAL_I32(anim.is_running(), true);
    ASSUME_ITS_EQUAL_I32((int32_t)anim.value(), 5);
    ASSUME_ITS_EQUAL_I32(anim.handle()->loop, true);
}

// Test: C++ Spinner wrapper supports built-in and custom frame sequences.
FOSSIL_TEST(cpp_test_spinner_wrapper) {
    fossil::fi::Spinner spinner;
    const char *custom[3] = { "a", "b", "c" };

    ASSUME_ITS_EQUAL_PTR(spinner.frame(), fossil_fi_spinner_frame(spinner.handle()));
    ASSUME_ITS_EQUAL_I32(spinner.init(FOSSIL_FI_SPINNER_ASCII, 100.0f), 0);
    spinner.update(250.0f);
    ASSUME_ITS_EQUAL_I32(spinner.handle()->index, 2);
    spinner.stop();
    spinner.reset();
    ASSUME_ITS_EQUAL_I32(spinner.handle()->index, 0);

    ASSUME_ITS_EQUAL_I32(spinner.init_custom(custom, 3, 10.0f), 0);
    spinner.update(25.0f);
    ASSUME_ITS_EQUAL_PTR(spinner.frame(), custom[spinner.handle()->index]);
    spinner.start();
    ASSUME_ITS_EQUAL_I32(spinner.handle()->running, true);
}

// Test: C++ AnimGroup accepts wrapped animations and updates/removes them.
FOSSIL_TEST(cpp_test_animation_group_wrapper) {
    fossil::fi::Animation a;
    fossil::fi::Animation b;
    fossil::fi::AnimGroup group(2);

    ASSUME_ITS_EQUAL_I32(a.configure(0.0f, 10.0f, 100.0f, FOSSIL_FI_EASE_LINEAR), 0);
    ASSUME_ITS_EQUAL_I32(b.configure(10.0f, 20.0f, 100.0f, FOSSIL_FI_EASE_LINEAR), 0);
    a.start();
    b.start();
    ASSUME_ITS_EQUAL_I32(group.add(a), 0);
    ASSUME_ITS_EQUAL_I32(group.add(b.handle()), 0);
    ASSUME_ITS_EQUAL_I32(group.update(25.0f), 4);
    ASSUME_ITS_EQUAL_I32((int32_t)a.value(), 10);
    ASSUME_ITS_EQUAL_I32((int32_t)b.value(), 20);
    ASSUME_ITS_EQUAL_I32(group.remove(a.handle()), true);
    ASSUME_ITS_EQUAL_I32(group.remove(a.handle()), false);
    ASSUME_ITS_EQUAL_I32(group.update(25.0f), 2);
}

// Test: C++ free functions expose easing and monotonic delta helpers.
FOSSIL_TEST(cpp_test_animation_wrapper_helpers) {
    uint64_t last = 1000;

    ASSUME_ITS_EQUAL_I32((int32_t)(fossil::fi::ease(FOSSIL_FI_EASE_IN_QUAD, 0.5f) * 100.0f), 25);
    ASSUME_ITS_EQUAL_I32((int32_t)fossil::fi::delta_ms(1100, &last, 50.0f), 50);
    ASSUME_ITS_EQUAL_U32(last, 1100);
    ASSUME_ITS_EQUAL_I32((int32_t)fossil::fi::delta_ms(1200, &last), 100);
    ASSUME_ITS_EQUAL_U32(last, 1200);
    ASSUME_ITS_EQUAL_I32(fossil::fi::now_ms() > 0, true);
}

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Pool
// * * * * * * * * * * * * * * * * * * * * * * * *
FOSSIL_TEST_GROUP(cpp_animation_tests) {
    FOSSIL_ADD_TEST(cpp_animation_suite, cpp_test_animation_wrapper);
    FOSSIL_ADD_TEST(cpp_animation_suite, cpp_test_animation_wrapper_options);
    FOSSIL_ADD_TEST(cpp_animation_suite, cpp_test_spinner_wrapper);
    FOSSIL_ADD_TEST(cpp_animation_suite, cpp_test_animation_group_wrapper);
    FOSSIL_ADD_TEST(cpp_animation_suite, cpp_test_animation_wrapper_helpers);

    FOSSIL_ADD_SUITE(cpp_animation_suite);
}
