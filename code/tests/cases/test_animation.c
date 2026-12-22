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
FOSSIL_SUITE(c_animation_suite);

// Setup function for the test suite
FOSSIL_SETUP(c_animation_suite) {
    // Setup code here
}

// Teardown function for the test suite
FOSSIL_TEARDOWN(c_animation_suite) {
    // Teardown code here
}

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Cases
// * * * * * * * * * * * * * * * * * * * * * * * *
// The test cases below are provided as samples, inspired
// by the Meson build system's approach of using test cases
// as samples for library usage.
// * * * * * * * * * * * * * * * * * * * * * * * *

// Test: Easing endpoints, clamping, and fallback behavior.
FOSSIL_TEST(c_test_animation_easing) {
    ASSUME_ITS_EQUAL_I32((int32_t)fossil_fi_ease(FOSSIL_FI_EASE_LINEAR, -1.0f), 0);
    ASSUME_ITS_EQUAL_I32((int32_t)fossil_fi_ease(FOSSIL_FI_EASE_LINEAR, 0.0f), 0);
    ASSUME_ITS_EQUAL_I32((int32_t)(fossil_fi_ease(FOSSIL_FI_EASE_IN_QUAD, 0.5f) * 100.0f), 25);
    ASSUME_ITS_EQUAL_I32((int32_t)(fossil_fi_ease(FOSSIL_FI_EASE_OUT_CUBIC, 0.5f) * 100.0f), 87);
    ASSUME_ITS_EQUAL_I32((int32_t)fossil_fi_ease(FOSSIL_FI_EASE_LINEAR, 2.0f), 1);
    ASSUME_ITS_EQUAL_I32((int32_t)(fossil_fi_ease((fossil_fi_easing_t)FOSSIL_FI_EASE_COUNT, 0.25f) * 100.0f), 25);
}

// Test: Animation initialization and configuration validate their inputs.
FOSSIL_TEST(c_test_animation_init_configure) {
    fossil_fi_animation_t anim;

    ASSUME_ITS_EQUAL_I32(fossil_fi_animation_init(NULL), -1);
    ASSUME_ITS_EQUAL_I32(fossil_fi_animation_init(&anim), 0);
    ASSUME_ITS_EQUAL_I32(anim.state, FOSSIL_FI_ANIM_IDLE);
    ASSUME_ITS_EQUAL_I32(anim.loop, false);
    ASSUME_ITS_EQUAL_I32(anim.ping_pong, false);
    ASSUME_ITS_EQUAL_I32(fossil_fi_animation_configure(NULL, 0.0f, 1.0f, 100.0f, FOSSIL_FI_EASE_LINEAR), -1);
    ASSUME_ITS_EQUAL_I32(fossil_fi_animation_configure(&anim, 0.0f, 1.0f, 0.0f, FOSSIL_FI_EASE_LINEAR), -1);
    ASSUME_ITS_EQUAL_I32(fossil_fi_animation_configure(&anim, 10.0f, 20.0f, 100.0f, FOSSIL_FI_EASE_IN_QUAD), 0);
    ASSUME_ITS_EQUAL_I32(anim.state, FOSSIL_FI_ANIM_IDLE);
    ASSUME_ITS_EQUAL_I32(anim.from, 10.0f);
    ASSUME_ITS_EQUAL_I32(anim.to, 20.0f);
}

// Test: A tween starts, updates, pauses, resumes, and finishes.
FOSSIL_TEST(c_test_animation_lifecycle) {
    fossil_fi_animation_t anim;

    fossil_fi_animation_init(&anim);
    fossil_fi_animation_configure(&anim, 0.0f, 100.0f, 100.0f, FOSSIL_FI_EASE_LINEAR);
    fossil_fi_animation_start(&anim);
    ASSUME_ITS_EQUAL_I32(fossil_fi_animation_is_running(&anim), true);
    ASSUME_ITS_EQUAL_I32(fossil_fi_animation_update(&anim, 25.0f), true);
    ASSUME_ITS_EQUAL_I32((int32_t)fossil_fi_animation_value(&anim), 50);

    fossil_fi_animation_pause(&anim);
    ASSUME_ITS_EQUAL_I32(anim.state, FOSSIL_FI_ANIM_PAUSED);
    ASSUME_ITS_EQUAL_I32(fossil_fi_animation_update(&anim, 50.0f), false);
    fossil_fi_animation_resume(&anim);
    ASSUME_ITS_EQUAL_I32(fossil_fi_animation_is_running(&anim), true);
    fossil_fi_animation_update(&anim, 75.0f);
    ASSUME_ITS_EQUAL_I32(fossil_fi_animation_is_finished(&anim), true);
    ASSUME_ITS_EQUAL_I32((int32_t)fossil_fi_animation_value(&anim), 100);
}

// Test: Zero-duration and stop behavior are handled safely.
FOSSIL_TEST(c_test_animation_zero_and_stop) {
    fossil_fi_animation_t anim;

    fossil_fi_animation_init(&anim);
    fossil_fi_animation_configure(&anim, 5.0f, 9.0f, 10.0f, FOSSIL_FI_EASE_LINEAR);
    anim.duration_ms = 0.0f;
    fossil_fi_animation_start(&anim);
    ASSUME_ITS_EQUAL_I32(anim.state, FOSSIL_FI_ANIM_FINISHED);
    ASSUME_ITS_EQUAL_I32((int32_t)fossil_fi_animation_value(&anim), 9);

    fossil_fi_animation_stop(&anim);
    ASSUME_ITS_EQUAL_I32(anim.state, FOSSIL_FI_ANIM_IDLE);
    ASSUME_ITS_EQUAL_I32((int32_t)fossil_fi_animation_value(&anim), 5);
    ASSUME_ITS_EQUAL_I32(fossil_fi_animation_update(NULL, 10.0f), false);
}

static int completion_count;
static void test_animation_complete(fossil_fi_animation_t *anim, void *user) {
    (void)anim;
    (void)user;
    ++completion_count;
}

// Test: Looping and completion callbacks operate once per cycle.
FOSSIL_TEST(c_test_animation_loop_callback) {
    fossil_fi_animation_t anim;

    completion_count = 0;
    fossil_fi_animation_init(&anim);
    fossil_fi_animation_configure(&anim, 0.0f, 10.0f, 50.0f, FOSSIL_FI_EASE_LINEAR);
    fossil_fi_animation_set_complete(&anim, test_animation_complete, &completion_count);
    fossil_fi_animation_set_loop(&anim, true);
    fossil_fi_animation_start(&anim);
    fossil_fi_animation_update(&anim, 75.0f);

    ASSUME_ITS_EQUAL_I32(completion_count, 1);
    ASSUME_ITS_EQUAL_I32(anim.state, FOSSIL_FI_ANIM_RUNNING);
    ASSUME_ITS_EQUAL_I32((int32_t)fossil_fi_animation_value(&anim), 5);
}

// Test: Ping-pong alternates between forward and reverse cycles.
FOSSIL_TEST(c_test_animation_ping_pong) {
    fossil_fi_animation_t anim;

    fossil_fi_animation_init(&anim);
    fossil_fi_animation_configure(&anim, 0.0f, 100.0f, 100.0f, FOSSIL_FI_EASE_LINEAR);
    fossil_fi_animation_set_ping_pong(&anim, true);
    fossil_fi_animation_start(&anim);
    fossil_fi_animation_update(&anim, 125.0f);

    ASSUME_ITS_EQUAL_I32(anim.loop, true);
    ASSUME_ITS_EQUAL_I32(anim.forward, false);
    ASSUME_ITS_EQUAL_I32((int32_t)fossil_fi_animation_value(&anim), 75);
}

// Test: Built-in and custom spinners advance and expose frame strings.
FOSSIL_TEST(c_test_animation_spinner) {
    fossil_fi_spinner_t spinner;
    const char *custom[3] = { "a", "b", "c" };

    ASSUME_ITS_EQUAL_I32(fossil_fi_spinner_init(NULL, FOSSIL_FI_SPINNER_ASCII, 100.0f), -1);
    ASSUME_ITS_EQUAL_I32(fossil_fi_spinner_init(&spinner, FOSSIL_FI_SPINNER_CUSTOM, 100.0f), -1);
    ASSUME_ITS_EQUAL_I32(fossil_fi_spinner_init(&spinner, FOSSIL_FI_SPINNER_ASCII, 100.0f), 0);
    ASSUME_ITS_EQUAL_PTR(fossil_fi_spinner_frame(&spinner), fossil_fi_spinner_frame(&spinner));
    fossil_fi_spinner_update(&spinner, 250.0f);
    ASSUME_ITS_EQUAL_I32(spinner.index, 2);

    fossil_fi_spinner_stop(&spinner);
    fossil_fi_spinner_reset(&spinner);
    ASSUME_ITS_EQUAL_I32(spinner.index, 0);
    ASSUME_ITS_EQUAL_I32(fossil_fi_spinner_init_custom(&spinner, custom, 3, 10.0f), 0);
    fossil_fi_spinner_update(&spinner, 25.0f);
    ASSUME_ITS_EQUAL_PTR(fossil_fi_spinner_frame(&spinner), custom[spinner.index]);
    fossil_fi_spinner_start(&spinner);
}

// Test: Animation groups batch updates and remove entries correctly.
FOSSIL_TEST(c_test_animation_group) {
    fossil_fi_animation_t a;
    fossil_fi_animation_t b;
    fossil_fi_anim_group_t group;

    fossil_fi_animation_init(&a);
    fossil_fi_animation_init(&b);
    fossil_fi_animation_configure(&a, 0.0f, 10.0f, 100.0f, FOSSIL_FI_EASE_LINEAR);
    fossil_fi_animation_configure(&b, 10.0f, 20.0f, 100.0f, FOSSIL_FI_EASE_LINEAR);
    fossil_fi_animation_start(&a);
    fossil_fi_animation_start(&b);

    ASSUME_ITS_EQUAL_I32(fossil_fi_anim_group_create(NULL, 8), -1);
    ASSUME_ITS_EQUAL_I32(fossil_fi_anim_group_create(&group, 2), 0);
    ASSUME_ITS_EQUAL_I32(fossil_fi_anim_group_add(&group, &a), 0);
    ASSUME_ITS_EQUAL_I32(fossil_fi_anim_group_add(&group, &b), 0);
    ASSUME_ITS_EQUAL_I32(fossil_fi_anim_group_update(&group, 25.0f), 4);
    ASSUME_ITS_EQUAL_I32(fossil_fi_anim_group_remove(&group, &a), true);
    ASSUME_ITS_EQUAL_I32(fossil_fi_anim_group_remove(&group, &a), false);
    ASSUME_ITS_EQUAL_I32(fossil_fi_anim_group_update(&group, 25.0f), 2);
    fossil_fi_anim_group_destroy(&group);
}

// Test: Monotonic delta helper clamps and updates the last timestamp.
FOSSIL_TEST(c_test_animation_delta) {
    uint64_t last = 1000;
    float delta;

    delta = fossil_fi_anim_delta_ms(1100, &last, 50.0f);
    ASSUME_ITS_EQUAL_I32((int32_t)delta, 50);
    ASSUME_ITS_EQUAL_U32(last, 1100);
    delta = fossil_fi_anim_delta_ms(1200, &last, 0.0f);
    ASSUME_ITS_EQUAL_I32((int32_t)delta, 100);
    delta = fossil_fi_anim_delta_ms(1300, NULL, 50.0f);
    ASSUME_ITS_EQUAL_I32((int32_t)delta, 0);
}

// Test: Invalid animation and spinner inputs remain harmless.
FOSSIL_TEST(c_test_animation_invalid_inputs) {
    fossil_fi_animation_t anim = {0};
    fossil_fi_spinner_t spinner = {0};

    fossil_fi_animation_set_complete(NULL, NULL, NULL);
    fossil_fi_animation_set_loop(NULL, true);
    fossil_fi_animation_set_ping_pong(NULL, true);
    fossil_fi_animation_start(NULL);
    fossil_fi_animation_pause(NULL);
    fossil_fi_animation_resume(NULL);
    fossil_fi_animation_stop(NULL);
    fossil_fi_animation_set_complete(&anim, NULL, NULL);

    fossil_fi_spinner_update(NULL, 10.0f);
    fossil_fi_spinner_start(NULL);
    fossil_fi_spinner_stop(NULL);
    fossil_fi_spinner_reset(NULL);
    ASSUME_ITS_EQUAL_PTR(fossil_fi_spinner_frame(NULL), fossil_fi_spinner_frame(NULL));
    ASSUME_ITS_EQUAL_I32(fossil_fi_spinner_init_custom(&spinner, NULL, 3, 10.0f), -1);
    ASSUME_ITS_EQUAL_I32(fossil_fi_spinner_init_custom(&spinner, (const char *const *)0, 0, 10.0f), -1);
    ASSUME_ITS_EQUAL_I32(fossil_fi_spinner_init_custom(&spinner, NULL, 3, 0.0f), -1);
}

// * * * * * * * * * * * * * * * * * * * * * * * *
// * Fossil Logic Test Pool
// * * * * * * * * * * * * * * * * * * * * * * * *
FOSSIL_TEST_GROUP(c_animation_tests) {
    FOSSIL_ADD_TEST(c_animation_suite, c_test_animation_easing);
    FOSSIL_ADD_TEST(c_animation_suite, c_test_animation_init_configure);
    FOSSIL_ADD_TEST(c_animation_suite, c_test_animation_lifecycle);
    FOSSIL_ADD_TEST(c_animation_suite, c_test_animation_zero_and_stop);
    FOSSIL_ADD_TEST(c_animation_suite, c_test_animation_loop_callback);
    FOSSIL_ADD_TEST(c_animation_suite, c_test_animation_ping_pong);
    FOSSIL_ADD_TEST(c_animation_suite, c_test_animation_spinner);
    FOSSIL_ADD_TEST(c_animation_suite, c_test_animation_group);
    FOSSIL_ADD_TEST(c_animation_suite, c_test_animation_delta);
    FOSSIL_ADD_TEST(c_animation_suite, c_test_animation_invalid_inputs);

    FOSSIL_ADD_SUITE(c_animation_suite);
}
