/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef Q2_UTILITY_EXTRA_TOOLS_H
#define Q2_UTILITY_EXTRA_TOOLS_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <time.h>

typedef enum {
    TOOL_POMODORO, TOOL_METRONOME, TOOL_CONVERTER, TOOL_RANDOM,
    TOOL_COUNTDOWN, TOOL_DATE, TOOL_ENGINEERING, TOOL_COUNTER,
    TOOL_COUNT
} ToolKind;

typedef struct {
    int64_t due_ms, remaining_ms;
    int work_minutes, break_minutes, sessions, phase;
    bool running;
} PomodoroState;

typedef struct {
    int bpm, beats_per_bar;
    int64_t start_ms, last_tap_ms;
    bool running, muted;
} MetronomeState;

typedef struct {
    int64_t due_ms, remaining_ms, preset_ms;
    bool running;
} CountdownState;

typedef struct {
    int kind, from, to;
    char entry[24];
    bool fresh;
} ConverterState;

typedef struct {
    uint32_t seed;
    int kind, lo, hi, result;
} RandomState;

typedef struct {
    int delta;
} DateState;

typedef struct {
    int mode, field;
    double a, b, c;
} EngineeringState;

typedef struct {
    int selected, values[4];
    char path[320];
    bool save_error;
} EventCounterState;

typedef struct {
    PomodoroState pomo;
    MetronomeState metro;
    CountdownState countdown;
    ConverterState converter;
    RandomState random;
    DateState date;
    EngineeringState engineering;
    EventCounterState counter;
} ExtraTools;

const char *converter_category(const ConverterState *s);
const char *converter_unit(const ConverterState *s, bool target);
bool converter_result(const ConverterState *s, double *out);
void extra_init(ExtraTools *tools, const char *task_path);
void extra_enter(ExtraTools *tools, ToolKind kind, int64_t now);
void extra_tick(ExtraTools *tools, int64_t now);

/* Classic metronome geometry (pure, testable, no drawing): the pendulum
 * swings sinusoidally at the beat, and the sliding weight sits on the
 * tempo scale — higher BPM, lower on the rod. Angles are degrees from
 * vertical, positive to the right; the beat ticks as the pendulum
 * crosses the centre (phase 0 and 0.5). */
#define METRO_PENDULUM_MAX_DEG 24.0
/* Zero-based beat index, or -1 when stopped. */
/* Generate a 20 ms decaying stereo PCM click at 48 kHz. */
#define METRO_CLICK_FRAMES 960
void metro_click_pcm(int16_t *stereo, bool accent);
int64_t metro_beat_index(const MetronomeState *m, int64_t now);
double metro_pendulum_angle_deg(int bpm, int64_t elapsed_ms);
double metro_weight_dist(int bpm); /* pivot -> weight, px (40..115) */
int metro_scale_y(int bpm, int pivot_y); /* y of a tempo mark on the face */
/* Pendulum rod direction for an angle in degrees: (sin, cos), so the
 * screen point is pivot + dist * (sx, -cy). No libm. */
void metro_rod_dir(double angle_deg, double *sx, double *cy);
void extra_action(ExtraTools *tools, ToolKind kind, int code, int64_t now,
                  const struct tm *today);
int extra_button_count(ToolKind kind);
const char *extra_button_label(const ExtraTools *tools, ToolKind kind, int button);
void extra_display(const ExtraTools *tools, ToolKind kind, int64_t now,
                   const struct tm *today, char *line1, size_t size1,
                   char *line2, size_t size2, char *line3, size_t size3);
#endif
