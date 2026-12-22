/**
 * -----------------------------------------------------------------------------
 * Project: Fossil Logic
 *
 * This file is part of the Fossil Logic project, which aims to develop
 * high-performance, cross-platform applications and libraries. The code
 * contained herein is licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License. You may obtain
 * a copy of the License at:
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied. See the
 * License for the specific language governing permissions and limitations
 * under the License.
 *
 * Author: Michael Gene Brockus (Dreamer)
 * Date: 04/05/2013
 *
 * Copyright (C) 2013-Current Fossil Logic. All rights reserved.
 * -----------------------------------------------------------------------------
 */
#ifndef FOSSIL_FI_ANIMATION_H
#define FOSSIL_FI_ANIMATION_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ------------------------------------------------------------
 * Easing curves
 * ------------------------------------------------------------ */

/**
 * @brief Named easing functions applied to a normalized time [0, 1].
 * @note All curves map t in [0,1] to an output in approximately [0,1].
 *       Bounce and elastic variants may overshoot slightly.
 */
typedef enum {
    FOSSIL_FI_EASE_LINEAR = 0,       /**< Constant speed. */
    FOSSIL_FI_EASE_IN_QUAD,          /**< Accelerate (t^2). */
    FOSSIL_FI_EASE_OUT_QUAD,         /**< Decelerate. */
    FOSSIL_FI_EASE_IN_OUT_QUAD,      /**< Accelerate then decelerate. */
    FOSSIL_FI_EASE_IN_CUBIC,         /**< Stronger accelerate (t^3). */
    FOSSIL_FI_EASE_OUT_CUBIC,        /**< Stronger decelerate. */
    FOSSIL_FI_EASE_IN_OUT_CUBIC,     /**< Stronger in-out. */
    FOSSIL_FI_EASE_IN_SINE,          /**< Sinusoidal ease-in. */
    FOSSIL_FI_EASE_OUT_SINE,         /**< Sinusoidal ease-out. */
    FOSSIL_FI_EASE_IN_OUT_SINE,      /**< Sinusoidal in-out. */
    FOSSIL_FI_EASE_OUT_BOUNCE,       /**< Bounce at the end. */
    FOSSIL_FI_EASE_IN_OUT_BOUNCE,    /**< Bounce in and out. */
    FOSSIL_FI_EASE_OUT_ELASTIC,      /**< Elastic overshoot at the end. */
    FOSSIL_FI_EASE_COUNT             /**< Sentinel; not a valid easing. */
} fossil_fi_easing_t;

/**
 * @brief Apply an easing curve to a normalized time value.
 * @param easing Curve to apply.
 * @param t Normalized time in [0, 1]; values outside are clamped.
 * @return Eased value, typically in [0, 1] (bounce/elastic may overshoot).
 * @note Unknown or out-of-range easing identifiers fall back to linear.
 */
float fossil_fi_ease(fossil_fi_easing_t easing, float t);

/* ------------------------------------------------------------
 * Single animation (float tween)
 * ------------------------------------------------------------ */

/**
 * @brief Lifecycle state of a single animation instance.
 */
typedef enum {
    FOSSIL_FI_ANIM_IDLE = 0,     /**< Created but not started, or reset. */
    FOSSIL_FI_ANIM_RUNNING,      /**< Advancing with each update. */
    FOSSIL_FI_ANIM_PAUSED,       /**< Held at the current elapsed time. */
    FOSSIL_FI_ANIM_FINISHED      /**< Reached the end (unless looping). */
} fossil_fi_anim_state_t;

typedef struct fossil_fi_animation fossil_fi_animation_t;

/**
 * @brief Optional completion callback.
 * @param anim Animation that finished one cycle.
 * @param user Opaque pointer supplied at create/start time.
 * @note For looping animations the callback fires once per cycle.
 */
typedef void (*fossil_fi_anim_complete_fn)(fossil_fi_animation_t *anim, void *user);

/**
 * @brief Retained-mode float tween driven by delta time.
 *
 * Coordinates and progress values are plain floats so the same primitive can
 * drive widget positions, progress bars, opacity-like factors, or any other
 * scalar the application owns.  The library never writes back into widgets;
 * the caller samples `current` (or uses the helper getters) each frame.
 */
struct fossil_fi_animation {
    float from;                      /**< Start value. */
    float to;                        /**< End value. */
    float current;                   /**< Latest interpolated value. */
    float duration_ms;               /**< Total duration of one cycle in ms. */
    float elapsed_ms;                /**< Time accumulated in the current cycle. */
    fossil_fi_easing_t easing;       /**< Curve applied to normalized time. */
    fossil_fi_anim_state_t state;    /**< Idle / running / paused / finished. */
    bool loop;                       /**< Restart from the beginning when finished. */
    bool ping_pong;                  /**< Alternate direction each cycle (implies loop). */
    bool forward;                    /**< Internal direction flag for ping-pong. */
    fossil_fi_anim_complete_fn on_complete; /**< Optional per-cycle callback. */
    void *user_data;                 /**< Opaque context for the callback. */
};

/**
 * @brief Initialise an animation to idle with sensible defaults.
 * @param anim Storage to clear and initialise; must not be null.
 * @return 0 on success, -1 if anim is null.
 * @note Sets from=to=current=0, duration_ms=0, easing=LINEAR, state=IDLE,
 *       loop/ping_pong=false, and clears the completion callback.
 */
int32_t fossil_fi_animation_init(fossil_fi_animation_t *anim);

/**
 * @brief Configure a one-shot or looping float tween.
 * @param anim Animation to configure; must not be null.
 * @param from Start value.
 * @param to End value.
 * @param duration_ms Duration of one cycle in milliseconds; must be > 0.
 * @param easing Easing curve to apply.
 * @return 0 on success, -1 for null anim or non-positive duration.
 * @note Does not start the animation; call fossil_fi_animation_start afterwards.
 *       Existing callback and user_data are left unchanged.
 */
int32_t fossil_fi_animation_configure(fossil_fi_animation_t *anim,
                                      float from, float to,
                                      float duration_ms,
                                      fossil_fi_easing_t easing);

/**
 * @brief Set or clear the completion callback.
 * @param anim Animation to update; null is ignored.
 * @param fn Callback invoked at the end of each cycle, or null to clear.
 * @param user Opaque pointer passed to the callback.
 * @return Nothing.
 */
void fossil_fi_animation_set_complete(fossil_fi_animation_t *anim,
                                      fossil_fi_anim_complete_fn fn,
                                      void *user);

/**
 * @brief Enable or disable looping.
 * @param anim Animation to update; null is ignored.
 * @param loop True to restart from the beginning when finished.
 * @return Nothing.
 * @note Enabling ping-pong also forces loop to true.
 */
void fossil_fi_animation_set_loop(fossil_fi_animation_t *anim, bool loop);

/**
 * @brief Enable or disable ping-pong (alternate direction each cycle).
 * @param anim Animation to update; null is ignored.
 * @param ping_pong True to reverse direction after each cycle.
 * @return Nothing.
 * @note Enabling ping-pong also sets loop to true.
 */
void fossil_fi_animation_set_ping_pong(fossil_fi_animation_t *anim, bool ping_pong);

/**
 * @brief Start or restart an animation from the beginning.
 * @param anim Animation to start; null is ignored.
 * @return Nothing.
 * @note Resets elapsed time, sets current to the start value of the current
 *       direction, and moves state to RUNNING.  A zero duration finishes
 *       immediately.
 */
void fossil_fi_animation_start(fossil_fi_animation_t *anim);

/**
 * @brief Pause a running animation.
 * @param anim Animation to pause; null or non-running instances are ignored.
 * @return Nothing.
 * @note State becomes PAUSED; elapsed time is retained.
 */
void fossil_fi_animation_pause(fossil_fi_animation_t *anim);

/**
 * @brief Resume a paused animation.
 * @param anim Animation to resume; null or non-paused instances are ignored.
 * @return Nothing.
 * @note State becomes RUNNING; elapsed time is retained.
 */
void fossil_fi_animation_resume(fossil_fi_animation_t *anim);

/**
 * @brief Stop and reset an animation to idle.
 * @param anim Animation to stop; null is ignored.
 * @return Nothing.
 * @note Sets state to IDLE, elapsed to zero, and current to from.
 */
void fossil_fi_animation_stop(fossil_fi_animation_t *anim);

/**
 * @brief Advance an animation by a time delta.
 * @param anim Animation to update; null is ignored.
 * @param dt_ms Elapsed milliseconds since the previous update; negative values
 *              are treated as zero.
 * @return true if the animation is still running after the update; false if it
 *         is idle, paused, or has finished.
 * @note When a cycle completes the optional completion callback is invoked.
 *       Looping / ping-pong animations restart automatically.
 */
bool fossil_fi_animation_update(fossil_fi_animation_t *anim, float dt_ms);

/**
 * @brief Sample the current interpolated value.
 * @param anim Animation to query; null returns 0.
 * @return The latest current value.
 */
float fossil_fi_animation_value(const fossil_fi_animation_t *anim);

/**
 * @brief Sample the current value rounded to the nearest integer.
 * @param anim Animation to query; null returns 0.
 * @return Nearest integer to the current value.
 */
int fossil_fi_animation_value_int(const fossil_fi_animation_t *anim);

/**
 * @brief Query whether an animation is currently running.
 * @param anim Animation to query; null returns false.
 * @return true only when state is RUNNING.
 */
bool fossil_fi_animation_is_running(const fossil_fi_animation_t *anim);

/**
 * @brief Query whether an animation has finished its current cycle.
 * @param anim Animation to query; null returns false.
 * @return true only when state is FINISHED.
 */
bool fossil_fi_animation_is_finished(const fossil_fi_animation_t *anim);

/* ------------------------------------------------------------
 * Spinner (frame sequence)
 * ------------------------------------------------------------ */

/**
 * @brief Built-in spinner glyph sets.
 */
typedef enum {
    FOSSIL_FI_SPINNER_ASCII = 0,     /**< | / - \\ */
    FOSSIL_FI_SPINNER_DOTS,          /**< . o O o  (and variants) */
    FOSSIL_FI_SPINNER_BRAILLE,       /**< Braille dots ⠋⠙⠹⠸⠼⠴⠦⠧⠇⠏ */
    FOSSIL_FI_SPINNER_BLOCKS,        /**< ▁▂▃▄▅▆▇█ and reverse */
    FOSSIL_FI_SPINNER_ARROWS,        /**< ← ↖ ↑ ↗ → ↘ ↓ ↙ */
    FOSSIL_FI_SPINNER_CUSTOM         /**< User-supplied frames. */
} fossil_fi_spinner_kind_t;

/**
 * @brief Frame-based spinner driven by the same delta-time clock as tweens.
 *
 * The spinner owns no heap memory when using a built-in set.  Custom frames
 * are borrowed (caller retains ownership of the string array and the strings).
 */
typedef struct fossil_fi_spinner {
    fossil_fi_spinner_kind_t kind;   /**< Active glyph set. */
    const char *const *frames;       /**< Frame strings (NUL-terminated). */
    int frame_count;                 /**< Number of frames; must be > 0. */
    int index;                       /**< Current frame index. */
    float interval_ms;               /**< Milliseconds per frame. */
    float elapsed_ms;                /**< Time since last frame advance. */
    bool running;                    /**< Whether update advances the index. */
} fossil_fi_spinner_t;

/**
 * @brief Initialise a spinner with a built-in glyph set.
 * @param spinner Storage to initialise; must not be null.
 * @param kind Built-in set to use; CUSTOM is rejected.
 * @param interval_ms Milliseconds between frame advances; must be > 0.
 * @return 0 on success, -1 for invalid arguments.
 * @note Starts in the running state at frame 0.
 */
int32_t fossil_fi_spinner_init(fossil_fi_spinner_t *spinner,
                               fossil_fi_spinner_kind_t kind,
                               float interval_ms);

/**
 * @brief Initialise a spinner with caller-owned custom frames.
 * @param spinner Storage to initialise; must not be null.
 * @param frames Array of NUL-terminated frame strings; must not be null.
 * @param frame_count Number of frames; must be > 0.
 * @param interval_ms Milliseconds between frame advances; must be > 0.
 * @return 0 on success, -1 for invalid arguments.
 * @note Frames are borrowed; the caller must keep them valid while the
 *       spinner is used.  Starts running at frame 0.
 */
int32_t fossil_fi_spinner_init_custom(fossil_fi_spinner_t *spinner,
                                      const char *const *frames,
                                      int frame_count,
                                      float interval_ms);

/**
 * @brief Advance a spinner by a time delta.
 * @param spinner Spinner to update; null is ignored.
 * @param dt_ms Elapsed milliseconds; negative values are treated as zero.
 * @return Nothing.
 * @note Only advances while running is true.
 */
void fossil_fi_spinner_update(fossil_fi_spinner_t *spinner, float dt_ms);

/**
 * @brief Obtain the current frame string.
 * @param spinner Spinner to query; null returns an empty string.
 * @return Pointer to the current NUL-terminated frame, never null.
 */
const char *fossil_fi_spinner_frame(const fossil_fi_spinner_t *spinner);

/**
 * @brief Start or resume a spinner.
 * @param spinner Spinner to start; null is ignored.
 * @return Nothing.
 */
void fossil_fi_spinner_start(fossil_fi_spinner_t *spinner);

/**
 * @brief Pause a spinner without resetting the frame index.
 * @param spinner Spinner to stop; null is ignored.
 * @return Nothing.
 */
void fossil_fi_spinner_stop(fossil_fi_spinner_t *spinner);

/**
 * @brief Reset a spinner to frame 0 and clear elapsed time.
 * @param spinner Spinner to reset; null is ignored.
 * @return Nothing.
 * @note Does not change the running flag.
 */
void fossil_fi_spinner_reset(fossil_fi_spinner_t *spinner);

/* ------------------------------------------------------------
 * Animation group (batch update)
 * ------------------------------------------------------------ */

/**
 * @brief Fixed-capacity collection of animation pointers for batch updates.
 *
 * The group does not own the animations; it only stores pointers so a single
 * update call can advance an entire UI tree.
 */
typedef struct fossil_fi_anim_group {
    fossil_fi_animation_t **items;   /**< Caller-owned pointer array. */
    int count;                       /**< Current number of entries. */
    int capacity;                    /**< Allocated capacity of items. */
} fossil_fi_anim_group_t;

/**
 * @brief Create an empty animation group with an initial capacity.
 * @param group Storage to initialise; must not be null.
 * @param initial_capacity Starting slot count; values < 1 become 8.
 * @return 0 on success, -1 on allocation failure or null group.
 */
int32_t fossil_fi_anim_group_create(fossil_fi_anim_group_t *group,
                                    int initial_capacity);

/**
 * @brief Release the group's pointer array and clear the structure.
 * @param group Group to destroy; null is ignored.
 * @return Nothing.
 * @note Does not free or stop the individual animations.
 */
void fossil_fi_anim_group_destroy(fossil_fi_anim_group_t *group);

/**
 * @brief Append an animation pointer to the group.
 * @param group Group to update; must not be null.
 * @param anim Animation to track; must not be null.
 * @return 0 on success, -1 on null arguments or reallocation failure.
 * @note Duplicate pointers are allowed; the group does not deduplicate.
 */
int32_t fossil_fi_anim_group_add(fossil_fi_anim_group_t *group,
                                 fossil_fi_animation_t *anim);

/**
 * @brief Remove the first occurrence of an animation pointer.
 * @param group Group to update; null is ignored.
 * @param anim Animation to remove; null is ignored.
 * @return true if an entry was removed; false otherwise.
 */
bool fossil_fi_anim_group_remove(fossil_fi_anim_group_t *group,
                                 fossil_fi_animation_t *anim);

/**
 * @brief Advance every animation in the group by the same delta.
 * @param group Group to update; null is ignored.
 * @param dt_ms Elapsed milliseconds for this frame.
 * @return Number of animations that are still running after the update.
 */
int fossil_fi_anim_group_update(fossil_fi_anim_group_t *group, float dt_ms);

/* ------------------------------------------------------------
 * Monotonic clock helper (optional convenience)
 * ------------------------------------------------------------ */

/**
 * @brief Read a monotonic clock in milliseconds.
 * @return Milliseconds since an arbitrary epoch, or 0 if unavailable.
 * @note Preferred for computing dt between frames.  Falls back to a
 *       wall-clock approximation when a monotonic source is missing.
 */
uint64_t fossil_fi_anim_now_ms(void);

/**
 * @brief Compute a clamped delta between two timestamps.
 * @param now_ms Current timestamp from fossil_fi_anim_now_ms.
 * @param last_ms Previous timestamp; updated to now_ms on return.
 * @param max_dt_ms Upper clamp for the returned delta (e.g. 100 ms); values
 *                  <= 0 disable the clamp.
 * @return Elapsed milliseconds, never negative, optionally clamped.
 * @note A null last_ms pointer returns 0 without side effects.
 */
float fossil_fi_anim_delta_ms(uint64_t now_ms, uint64_t *last_ms, float max_dt_ms);

#ifdef __cplusplus
} /* extern "C" */

namespace fossil::fi {

    /**
     * @brief Thin C++ wrapper around fossil_fi_animation_t.
     */
    class Animation {
    public:
        Animation() { fossil_fi_animation_init(&anim_); }

        int32_t configure(float from, float to, float duration_ms,
                          fossil_fi_easing_t easing = FOSSIL_FI_EASE_LINEAR) {
            return fossil_fi_animation_configure(&anim_, from, to, duration_ms, easing);
        }

        void set_complete(fossil_fi_anim_complete_fn fn, void *user = nullptr) {
            fossil_fi_animation_set_complete(&anim_, fn, user);
        }

        void set_loop(bool loop) { fossil_fi_animation_set_loop(&anim_, loop); }
        void set_ping_pong(bool ping_pong) { fossil_fi_animation_set_ping_pong(&anim_, ping_pong); }

        void start()  { fossil_fi_animation_start(&anim_); }
        void pause()  { fossil_fi_animation_pause(&anim_); }
        void resume() { fossil_fi_animation_resume(&anim_); }
        void stop()   { fossil_fi_animation_stop(&anim_); }

        bool update(float dt_ms) { return fossil_fi_animation_update(&anim_, dt_ms); }

        float value() const { return fossil_fi_animation_value(&anim_); }
        int value_int() const { return fossil_fi_animation_value_int(&anim_); }
        bool is_running() const { return fossil_fi_animation_is_running(&anim_); }
        bool is_finished() const { return fossil_fi_animation_is_finished(&anim_); }

        fossil_fi_animation_t* handle() { return &anim_; }
        const fossil_fi_animation_t* handle() const { return &anim_; }

    private:
        fossil_fi_animation_t anim_{};
    };

    /**
     * @brief Thin C++ wrapper around fossil_fi_spinner_t.
     */
    class Spinner {
    public:
        Spinner() {
            fossil_fi_spinner_init(&spinner_, FOSSIL_FI_SPINNER_ASCII, 80.0f);
        }

        int32_t init(fossil_fi_spinner_kind_t kind, float interval_ms) {
            return fossil_fi_spinner_init(&spinner_, kind, interval_ms);
        }

        int32_t init_custom(const char *const *frames, int frame_count,
                            float interval_ms) {
            return fossil_fi_spinner_init_custom(&spinner_, frames, frame_count, interval_ms);
        }

        void update(float dt_ms) { fossil_fi_spinner_update(&spinner_, dt_ms); }
        const char *frame() const { return fossil_fi_spinner_frame(&spinner_); }
        void start() { fossil_fi_spinner_start(&spinner_); }
        void stop()  { fossil_fi_spinner_stop(&spinner_); }
        void reset() { fossil_fi_spinner_reset(&spinner_); }

        fossil_fi_spinner_t* handle() { return &spinner_; }
        const fossil_fi_spinner_t* handle() const { return &spinner_; }

    private:
        fossil_fi_spinner_t spinner_{};
    };

    /**
     * @brief Thin C++ wrapper around fossil_fi_anim_group_t.
     */
    class AnimGroup {
    public:
        explicit AnimGroup(int initial_capacity = 8) {
            fossil_fi_anim_group_create(&group_, initial_capacity);
        }

        ~AnimGroup() { fossil_fi_anim_group_destroy(&group_); }

        AnimGroup(const AnimGroup&) = delete;
        AnimGroup& operator=(const AnimGroup&) = delete;

        int32_t add(fossil_fi_animation_t *anim) {
            return fossil_fi_anim_group_add(&group_, anim);
        }

        int32_t add(Animation& anim) {
            return fossil_fi_anim_group_add(&group_, anim.handle());
        }

        bool remove(fossil_fi_animation_t *anim) {
            return fossil_fi_anim_group_remove(&group_, anim);
        }

        int update(float dt_ms) {
            return fossil_fi_anim_group_update(&group_, dt_ms);
        }

        fossil_fi_anim_group_t* handle() { return &group_; }

    private:
        fossil_fi_anim_group_t group_{};
    };

    /** Apply an easing curve (C++ free-function style). */
    inline float ease(fossil_fi_easing_t easing, float t) {
        return fossil_fi_ease(easing, t);
    }

    /** Monotonic milliseconds. */
    inline uint64_t now_ms() { return fossil_fi_anim_now_ms(); }

    /** Clamped frame delta. */
    inline float delta_ms(uint64_t now, uint64_t *last, float max_dt = 100.0f) {
        return fossil_fi_anim_delta_ms(now, last, max_dt);
    }

} /* namespace fossil::fi */

#endif /* __cplusplus */

#endif /* FOSSIL_FI_ANIMATION_H */
