/**
 * -----------------------------------------------------------------------------
 * Project: Fossil Logic — Fossil Fi
 * event.c — keyboard / resize event polling (basic portable stub)
 * Licensed under Apache-2.0. Copyright (C) 2013-Current Fossil Logic.
 * -----------------------------------------------------------------------------
 */
#include "fossil/fi/animation.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#if defined(_WIN32)
#  include <windows.h>
#elif defined(__APPLE__) || defined(__linux__) || defined(__unix__)
#  include <time.h>
#endif

/* ------------------------------------------------------------
 * Internal helpers
 * ------------------------------------------------------------ */

static float clampf(float v, float lo, float hi)
{
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static float lerpf(float a, float b, float t)
{
    return a + (b - a) * t;
}

/* ------------------------------------------------------------
 * Easing
 * ------------------------------------------------------------ */

float fossil_fi_ease(fossil_fi_easing_t easing, float t)
{
    t = clampf(t, 0.0f, 1.0f);

    switch (easing) {
    case FOSSIL_FI_EASE_LINEAR:
        return t;

    case FOSSIL_FI_EASE_IN_QUAD:
        return t * t;

    case FOSSIL_FI_EASE_OUT_QUAD:
        return t * (2.0f - t);

    case FOSSIL_FI_EASE_IN_OUT_QUAD:
        return (t < 0.5f) ? (2.0f * t * t)
                          : (-1.0f + (4.0f - 2.0f * t) * t);

    case FOSSIL_FI_EASE_IN_CUBIC:
        return t * t * t;

    case FOSSIL_FI_EASE_OUT_CUBIC: {
        float u = t - 1.0f;
        return u * u * u + 1.0f;
    }

    case FOSSIL_FI_EASE_IN_OUT_CUBIC:
        if (t < 0.5f)
            return 4.0f * t * t * t;
        {
            float u = 2.0f * t - 2.0f;
            return 0.5f * u * u * u + 1.0f;
        }

    case FOSSIL_FI_EASE_IN_SINE:
        return 1.0f - cosf(t * 1.57079632679489661923f);

    case FOSSIL_FI_EASE_OUT_SINE:
        return sinf(t * 1.57079632679489661923f);

    case FOSSIL_FI_EASE_IN_OUT_SINE:
        return -0.5f * (cosf(3.14159265358979323846f * t) - 1.0f);

    case FOSSIL_FI_EASE_OUT_BOUNCE: {
        /* Classic piecewise bounce. */
        if (t < 1.0f / 2.75f)
            return 7.5625f * t * t;
        if (t < 2.0f / 2.75f) {
            t -= 1.5f / 2.75f;
            return 7.5625f * t * t + 0.75f;
        }
        if (t < 2.5f / 2.75f) {
            t -= 2.25f / 2.75f;
            return 7.5625f * t * t + 0.9375f;
        }
        t -= 2.625f / 2.75f;
        return 7.5625f * t * t + 0.984375f;
    }

    case FOSSIL_FI_EASE_IN_OUT_BOUNCE:
        if (t < 0.5f)
            return 0.5f * (1.0f - fossil_fi_ease(FOSSIL_FI_EASE_OUT_BOUNCE, 1.0f - 2.0f * t));
        return 0.5f * fossil_fi_ease(FOSSIL_FI_EASE_OUT_BOUNCE, 2.0f * t - 1.0f) + 0.5f;

    case FOSSIL_FI_EASE_OUT_ELASTIC: {
        if (t == 0.0f || t == 1.0f) return t;
        {
            float p = 0.3f;
            float s = p / 4.0f;
            return powf(2.0f, -10.0f * t) *
                       sinf((t - s) * 6.28318530717958647692f / p) +
                   1.0f;
        }
    }

    default:
        return t;
    }
}

/* ------------------------------------------------------------
 * Single animation
 * ------------------------------------------------------------ */

int32_t fossil_fi_animation_init(fossil_fi_animation_t *anim)
{
    if (!anim) return -1;
    memset(anim, 0, sizeof(*anim));
    anim->easing = FOSSIL_FI_EASE_LINEAR;
    anim->state = FOSSIL_FI_ANIM_IDLE;
    anim->forward = true;
    return 0;
}

int32_t fossil_fi_animation_configure(fossil_fi_animation_t *anim,
                                      float from, float to,
                                      float duration_ms,
                                      fossil_fi_easing_t easing)
{
    if (!anim || duration_ms <= 0.0f) return -1;
    anim->from = from;
    anim->to = to;
    anim->current = from;
    anim->duration_ms = duration_ms;
    anim->elapsed_ms = 0.0f;
    anim->easing = (easing >= 0 && easing < FOSSIL_FI_EASE_COUNT)
                       ? easing
                       : FOSSIL_FI_EASE_LINEAR;
    anim->state = FOSSIL_FI_ANIM_IDLE;
    anim->forward = true;
    return 0;
}

void fossil_fi_animation_set_complete(fossil_fi_animation_t *anim,
                                      fossil_fi_anim_complete_fn fn,
                                      void *user)
{
    if (!anim) return;
    anim->on_complete = fn;
    anim->user_data = user;
}

void fossil_fi_animation_set_loop(fossil_fi_animation_t *anim, bool loop)
{
    if (!anim) return;
    anim->loop = loop;
    if (!loop)
        anim->ping_pong = false;
}

void fossil_fi_animation_set_ping_pong(fossil_fi_animation_t *anim, bool ping_pong)
{
    if (!anim) return;
    anim->ping_pong = ping_pong;
    if (ping_pong)
        anim->loop = true;
}

void fossil_fi_animation_start(fossil_fi_animation_t *anim)
{
    if (!anim) return;
    anim->elapsed_ms = 0.0f;
    anim->forward = true;
    anim->current = anim->from;
    if (anim->duration_ms <= 0.0f) {
        anim->current = anim->to;
        anim->state = FOSSIL_FI_ANIM_FINISHED;
        if (anim->on_complete)
            anim->on_complete(anim, anim->user_data);
        return;
    }
    anim->state = FOSSIL_FI_ANIM_RUNNING;
}

void fossil_fi_animation_pause(fossil_fi_animation_t *anim)
{
    if (!anim || anim->state != FOSSIL_FI_ANIM_RUNNING) return;
    anim->state = FOSSIL_FI_ANIM_PAUSED;
}

void fossil_fi_animation_resume(fossil_fi_animation_t *anim)
{
    if (!anim || anim->state != FOSSIL_FI_ANIM_PAUSED) return;
    anim->state = FOSSIL_FI_ANIM_RUNNING;
}

void fossil_fi_animation_stop(fossil_fi_animation_t *anim)
{
    if (!anim) return;
    anim->elapsed_ms = 0.0f;
    anim->current = anim->from;
    anim->forward = true;
    anim->state = FOSSIL_FI_ANIM_IDLE;
}

bool fossil_fi_animation_update(fossil_fi_animation_t *anim, float dt_ms)
{
    if (!anim || anim->state != FOSSIL_FI_ANIM_RUNNING)
        return false;

    if (!(dt_ms >= 0.0f))
        dt_ms = 0.0f;

    anim->elapsed_ms += dt_ms;

    float duration = anim->duration_ms;
    if (duration <= 0.0f) {
        anim->current = anim->forward ? anim->to : anim->from;
        anim->state = FOSSIL_FI_ANIM_FINISHED;
        if (anim->on_complete)
            anim->on_complete(anim, anim->user_data);
        return false;
    }

    if (anim->elapsed_ms >= duration) {
        if (!anim->loop) {
            anim->elapsed_ms = duration;
            anim->current = anim->forward ? anim->to : anim->from;
            anim->state = FOSSIL_FI_ANIM_FINISHED;
            if (anim->on_complete)
                anim->on_complete(anim, anim->user_data);
            return false;
        }

        /* Preserve time beyond the cycle boundary instead of dropping it. */
        float completed_cycles = floorf(anim->elapsed_ms / duration);
        anim->elapsed_ms = fmodf(anim->elapsed_ms, duration);

        if (anim->ping_pong && fmodf(completed_cycles, 2.0f) >= 1.0f)
            anim->forward = !anim->forward;

        if (anim->on_complete)
            anim->on_complete(anim, anim->user_data);
    }

    float t = anim->elapsed_ms / duration;
    float eased = fossil_fi_ease(anim->easing, t);

    if (anim->forward)
        anim->current = lerpf(anim->from, anim->to, eased);
    else
        anim->current = lerpf(anim->to, anim->from, eased);

    return true;
}

float fossil_fi_animation_value(const fossil_fi_animation_t *anim)
{
    return anim ? anim->current : 0.0f;
}

int fossil_fi_animation_value_int(const fossil_fi_animation_t *anim)
{
    if (!anim) return 0;
    return (int)lroundf(anim->current);
}

bool fossil_fi_animation_is_running(const fossil_fi_animation_t *anim)
{
    return anim && anim->state == FOSSIL_FI_ANIM_RUNNING;
}

bool fossil_fi_animation_is_finished(const fossil_fi_animation_t *anim)
{
    return anim && anim->state == FOSSIL_FI_ANIM_FINISHED;
}

/* ------------------------------------------------------------
 * Spinner frames (static storage)
 * ------------------------------------------------------------ */

static const char *const spinner_ascii[] = {
    "|", "/", "-", "\\"
};

static const char *const spinner_dots[] = {
    ".", "o", "O", "o"
};

static const char *const spinner_braille[] = {
    "⠋", "⠙", "⠹", "⠸", "⠼", "⠴", "⠦", "⠧", "⠇", "⠏"
};

static const char *const spinner_blocks[] = {
    "▁", "▂", "▃", "▄", "▅", "▆", "▇", "█",
    "▇", "▆", "▅", "▄", "▃", "▂"
};

static const char *const spinner_arrows[] = {
    "←", "↖", "↑", "↗", "→", "↘", "↓", "↙"
};

static int32_t spinner_bind_builtin(fossil_fi_spinner_t *spinner,
                                    fossil_fi_spinner_kind_t kind)
{
    switch (kind) {
    case FOSSIL_FI_SPINNER_ASCII:
        spinner->frames = spinner_ascii;
        spinner->frame_count = (int)(sizeof(spinner_ascii) / sizeof(spinner_ascii[0]));
        break;
    case FOSSIL_FI_SPINNER_DOTS:
        spinner->frames = spinner_dots;
        spinner->frame_count = (int)(sizeof(spinner_dots) / sizeof(spinner_dots[0]));
        break;
    case FOSSIL_FI_SPINNER_BRAILLE:
        spinner->frames = spinner_braille;
        spinner->frame_count = (int)(sizeof(spinner_braille) / sizeof(spinner_braille[0]));
        break;
    case FOSSIL_FI_SPINNER_BLOCKS:
        spinner->frames = spinner_blocks;
        spinner->frame_count = (int)(sizeof(spinner_blocks) / sizeof(spinner_blocks[0]));
        break;
    case FOSSIL_FI_SPINNER_ARROWS:
        spinner->frames = spinner_arrows;
        spinner->frame_count = (int)(sizeof(spinner_arrows) / sizeof(spinner_arrows[0]));
        break;
    default:
        return -1;
    }
    spinner->kind = kind;
    return 0;
}

int32_t fossil_fi_spinner_init(fossil_fi_spinner_t *spinner,
                               fossil_fi_spinner_kind_t kind,
                               float interval_ms)
{
    if (!spinner || interval_ms <= 0.0f || kind == FOSSIL_FI_SPINNER_CUSTOM)
        return -1;
    memset(spinner, 0, sizeof(*spinner));
    if (spinner_bind_builtin(spinner, kind) != 0)
        return -1;
    spinner->interval_ms = interval_ms;
    spinner->index = 0;
    spinner->elapsed_ms = 0.0f;
    spinner->running = true;
    return 0;
}

int32_t fossil_fi_spinner_init_custom(fossil_fi_spinner_t *spinner,
                                      const char *const *frames,
                                      int frame_count,
                                      float interval_ms)
{
    if (!spinner || !frames || frame_count <= 0 || interval_ms <= 0.0f)
        return -1;
    memset(spinner, 0, sizeof(*spinner));
    spinner->kind = FOSSIL_FI_SPINNER_CUSTOM;
    spinner->frames = frames;
    spinner->frame_count = frame_count;
    spinner->interval_ms = interval_ms;
    spinner->index = 0;
    spinner->elapsed_ms = 0.0f;
    spinner->running = true;
    return 0;
}

void fossil_fi_spinner_update(fossil_fi_spinner_t *spinner, float dt_ms)
{
    if (!spinner || !spinner->running || !spinner->frames ||
        spinner->frame_count <= 0 || spinner->interval_ms <= 0.0f)
        return;

    if (dt_ms < 0.0f)
        dt_ms = 0.0f;

    spinner->elapsed_ms += dt_ms;
    while (spinner->elapsed_ms >= spinner->interval_ms) {
        spinner->elapsed_ms -= spinner->interval_ms;
        spinner->index = (spinner->index + 1) % spinner->frame_count;
    }
}

const char *fossil_fi_spinner_frame(const fossil_fi_spinner_t *spinner)
{
    static const char empty[] = "";
    if (!spinner || !spinner->frames || spinner->frame_count <= 0)
        return empty;
    int idx = spinner->index;
    if (idx < 0 || idx >= spinner->frame_count)
        idx = 0;
    return spinner->frames[idx] ? spinner->frames[idx] : empty;
}

void fossil_fi_spinner_start(fossil_fi_spinner_t *spinner)
{
    if (!spinner) return;
    spinner->running = true;
}

void fossil_fi_spinner_stop(fossil_fi_spinner_t *spinner)
{
    if (!spinner) return;
    spinner->running = false;
}

void fossil_fi_spinner_reset(fossil_fi_spinner_t *spinner)
{
    if (!spinner) return;
    spinner->index = 0;
    spinner->elapsed_ms = 0.0f;
}

/* ------------------------------------------------------------
 * Animation group
 * ------------------------------------------------------------ */

int32_t fossil_fi_anim_group_create(fossil_fi_anim_group_t *group,
                                    int initial_capacity)
{
    if (!group) return -1;
    memset(group, 0, sizeof(*group));
    if (initial_capacity < 1)
        initial_capacity = 8;
    if ((size_t)initial_capacity > SIZE_MAX / sizeof(fossil_fi_animation_t *))
        return -1;
    group->items = (fossil_fi_animation_t **)calloc(
        (size_t)initial_capacity, sizeof(fossil_fi_animation_t *));
    if (!group->items)
        return -1;
    group->capacity = initial_capacity;
    group->count = 0;
    return 0;
}

void fossil_fi_anim_group_destroy(fossil_fi_anim_group_t *group)
{
    if (!group) return;
    free(group->items);
    memset(group, 0, sizeof(*group));
}

int32_t fossil_fi_anim_group_add(fossil_fi_anim_group_t *group,
                                 fossil_fi_animation_t *anim)
{
    if (!group || !anim) return -1;

    if (group->count >= group->capacity) {
        int ncap = group->capacity > 0 ? group->capacity * 2 : 8;
        if (ncap < group->capacity ||
            (size_t)ncap > SIZE_MAX / sizeof(fossil_fi_animation_t *))
            return -1;
        fossil_fi_animation_t **n = (fossil_fi_animation_t **)realloc(
            group->items, (size_t)ncap * sizeof(fossil_fi_animation_t *));
        if (!n) return -1;
        group->items = n;
        group->capacity = ncap;
    }

    group->items[group->count++] = anim;
    return 0;
}

bool fossil_fi_anim_group_remove(fossil_fi_anim_group_t *group,
                                 fossil_fi_animation_t *anim)
{
    if (!group || !anim || !group->items || group->count <= 0)
        return false;

    for (int i = 0; i < group->count; ++i) {
        if (group->items[i] == anim) {
            for (int j = i; j < group->count - 1; ++j)
                group->items[j] = group->items[j + 1];
            group->items[--group->count] = NULL;
            return true;
        }
    }
    return false;
}

int fossil_fi_anim_group_update(fossil_fi_anim_group_t *group, float dt_ms)
{
    if (!group || !group->items || group->count <= 0)
        return 0;

    int updated = 0;
    int count = group->count < group->capacity ? group->count : group->capacity;
    for (int i = 0; i < count; ++i) {
        if (group->items[i]) {
            fossil_fi_animation_update(group->items[i], dt_ms);
            ++updated;
        }
    }
    return updated;
}

/* ------------------------------------------------------------
 * Clock helpers
 * ------------------------------------------------------------ */

uint64_t fossil_fi_anim_now_ms(void)
{
#if defined(_WIN32)
    /* QueryPerformanceCounter is monotonic on modern Windows. */
    static LARGE_INTEGER freq;
    static int init = 0;
    LARGE_INTEGER counter;
    if (!init) {
        if (!QueryPerformanceFrequency(&freq) || freq.QuadPart == 0)
            return (uint64_t)GetTickCount64();
        init = 1;
    }
    if (!QueryPerformanceCounter(&counter))
        return (uint64_t)GetTickCount64();
    return (uint64_t)((counter.QuadPart * 1000ULL) / (uint64_t)freq.QuadPart);
#elif defined(CLOCK_MONOTONIC)
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0)
        return 0;
    return (uint64_t)ts.tv_sec * 1000ULL + (uint64_t)ts.tv_nsec / 1000000ULL;
#else
    /* Best-effort wall clock; not monotonic across NTP steps. */
    struct timespec ts;
    if (clock_gettime(CLOCK_REALTIME, &ts) != 0)
        return 0;
    return (uint64_t)ts.tv_sec * 1000ULL + (uint64_t)ts.tv_nsec / 1000000ULL;
#endif
}

float fossil_fi_anim_delta_ms(uint64_t now_ms, uint64_t *last_ms, float max_dt_ms)
{
    if (!last_ms) return 0.0f;

    uint64_t last = *last_ms;
    *last_ms = now_ms;

    if (last == 0 || now_ms < last)
        return 0.0f;

    float dt = (float)(now_ms - last);
    if (max_dt_ms > 0.0f && dt > max_dt_ms)
        dt = max_dt_ms;
    return dt;
}
