/*
 * indic.h - terminal UI helpers for C/C++
 *
 * Colors, progress bars, spinners and cursor control, with no dependencies
 * beyond the C standard library and OS terminal headers.
 *
 * Usage:
 *     #define INDIC_IMPLEMENTATION  (in exactly one .c/.cpp file)
 *     #include "indic.h"
 *     indic_init();                       // once, at start of main()
 *     printf(INDIC_PAINT(INDIC_GREEN, "ok\n"));
 *
 * Options (define before including):
 *     INDIC_ASCII        use '#' and '-' instead of block characters
 *     INDIC_FORCE_TTY    assume the selected output accepts ANSI controls
 *     INDIC_FORCE_COLOR  emit styles even when ANSI controls are unavailable
 *
 * The options above only select compile-time defaults for the translation
 * unit that owns the implementation.  When indic is built as a separate
 * library (for example the CMake target), select the same options at runtime
 * before initialization:
 *     indic_set_flags(INDIC_FLAG_ASCII | INDIC_FLAG_FORCE_TTY);
 *
 * License: MIT (see LICENSE)
 */
#ifndef INDIC_H
#define INDIC_H

#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE) && !defined(_GNU_SOURCE)
  #define _POSIX_C_SOURCE 200809L
#endif

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <signal.h>
#include <errno.h>

#ifdef _WIN32
  #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
  #endif
  #include <windows.h>
  #include <io.h>
  #ifndef INDIC_ISATTY
    #define INDIC_ISATTY(f) _isatty(_fileno(f))
  #endif
#else
  #include <unistd.h>
  #include <sys/ioctl.h>
  #include <termios.h>
  #include <time.h>
  #include <sched.h>
  #ifndef INDIC_ISATTY
    #define INDIC_ISATTY(f) isatty(fileno(f))
  #endif
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define INDIC_RESET      "\033[0m"
#define INDIC_BOLD       "\033[1m"
#define INDIC_DIM        "\033[2m"
#define INDIC_ITALIC     "\033[3m"
#define INDIC_UNDERLINE  "\033[4m"
#define INDIC_REVERSE    "\033[7m"
#define INDIC_BLACK      "\033[30m"
#define INDIC_RED        "\033[31m"
#define INDIC_GREEN      "\033[32m"
#define INDIC_YELLOW     "\033[33m"
#define INDIC_BLUE       "\033[34m"
#define INDIC_MAGENTA    "\033[35m"
#define INDIC_CYAN       "\033[36m"
#define INDIC_WHITE      "\033[37m"
#define INDIC_BG_BLACK   "\033[40m"
#define INDIC_BG_RED     "\033[41m"
#define INDIC_BG_GREEN   "\033[42m"
#define INDIC_BG_YELLOW  "\033[43m"
#define INDIC_BG_BLUE    "\033[44m"
#define INDIC_BG_MAGENTA "\033[45m"
#define INDIC_BG_CYAN    "\033[46m"
#define INDIC_BG_WHITE   "\033[47m"

#define INDIC_PAINT(style, text) style text INDIC_RESET

typedef struct indic_context indic_context;

/*
 * Runtime configuration flags.  They must be set before initialization.
 * INDIC_FLAG_DEFAULT mirrors the INDIC_ASCII/INDIC_FORCE_TTY/INDIC_FORCE_COLOR
 * macros of the translation unit that includes this header.  Setting flags
 * replaces the defaults; combine them with INDIC_FLAG_DEFAULT to preserve the
 * compile-time choices.
 */
#define INDIC_FLAG_NONE        0u
#define INDIC_FLAG_ASCII       (1u << 0)
#define INDIC_FLAG_FORCE_TTY   (1u << 1)
#define INDIC_FLAG_FORCE_COLOR (1u << 2)

#ifdef INDIC_ASCII
  #define INDIC__DEFAULT_ASCII INDIC_FLAG_ASCII
#else
  #define INDIC__DEFAULT_ASCII INDIC_FLAG_NONE
#endif
#ifdef INDIC_FORCE_TTY
  #define INDIC__DEFAULT_TTY INDIC_FLAG_FORCE_TTY
#else
  #define INDIC__DEFAULT_TTY INDIC_FLAG_NONE
#endif
#ifdef INDIC_FORCE_COLOR
  #define INDIC__DEFAULT_COLOR INDIC_FLAG_FORCE_COLOR
#else
  #define INDIC__DEFAULT_COLOR INDIC_FLAG_NONE
#endif

#define INDIC_FLAG_DEFAULT \
    (INDIC__DEFAULT_ASCII | INDIC__DEFAULT_TTY | INDIC__DEFAULT_COLOR)

indic_context *indic_context_create(FILE *output);
void indic_context_destroy(indic_context *context);
int indic_context_set_output(indic_context *context, FILE *output);
int indic_context_set_flags(indic_context *context, unsigned flags);
unsigned indic_context_get_flags(indic_context *context);
int indic_context_init(indic_context *context);
const char *indic_context_style(indic_context *context, const char *s);
const char *indic_context_rgb(indic_context *context, int r, int g, int b);
const char *indic_context_bg_rgb(indic_context *context, int r, int g, int b);
const char *indic_context_color256(indic_context *context, int code);
const char *indic_context_bg_color256(indic_context *context, int code);
int indic_context_rgb_str(indic_context *context, char *buf, size_t buf_size,
                          int r, int g, int b);
int indic_context_bg_rgb_str(indic_context *context, char *buf, size_t buf_size,
                             int r, int g, int b);
int indic_context_color256_str(indic_context *context, char *buf,
                               size_t buf_size, int code);
int indic_context_bg_color256_str(indic_context *context, char *buf,
                                  size_t buf_size, int code);
int indic_context_vprintf(indic_context *context, const char *style,
                          const char *fmt, va_list ap);
int indic_context_printf(indic_context *context, const char *style,
                         const char *fmt, ...);
void indic_context_cursor_hide(indic_context *context);
void indic_context_cursor_show(indic_context *context);
int indic_context_term_width(indic_context *context);

int indic_set_output(FILE *output);
int indic_set_flags(unsigned flags);
unsigned indic_get_flags(void);
int indic_init(void);
const char *indic_style(const char *s);
const char *indic_rgb(int r, int g, int b);
const char *indic_bg_rgb(int r, int g, int b);
const char *indic_color256(int code);
const char *indic_bg_color256(int code);
int indic_rgb_str(char *buf, size_t buf_size, int r, int g, int b);
int indic_bg_rgb_str(char *buf, size_t buf_size, int r, int g, int b);
int indic_color256_str(char *buf, size_t buf_size, int code);
int indic_bg_color256_str(char *buf, size_t buf_size, int code);
int indic_vprintf(const char *style, const char *fmt, va_list ap);
int indic_printf(const char *style, const char *fmt, ...);
int indic_eprintf(const char *style, const char *fmt, ...);
void indic_cursor_hide(void);
void indic_cursor_show(void);

// Terminal width
int indic_term_width(void);

// Progress bar
/* Compile-time default glyphs.  At runtime, progress rendering follows
 * INDIC_FLAG_ASCII instead of these macros. */
#ifdef INDIC_ASCII
  #define INDIC__FULL  "#"
  #define INDIC__EMPTY "-"
#else
  #define INDIC__FULL  "\xE2\x96\x88" /* █ */
  #define INDIC__EMPTY "\xE2\x96\x91" /* ░ */
#endif

/*
 * Return the number of bytes needed for a progress string, including its
 * trailing NUL.  Returns 0 when width cannot be represented safely.
 */
size_t indic_progress_str_size(int width);

/*
 * Write a progress string to buf.  buf_size must include space for the NUL.
 * Returns 0 on success and -1 if buf is invalid or too small.
 */
int indic_progress_str(char *buf, size_t buf_size, double frac, int width);
void indic_context_progress(indic_context *context, double frac, int width);
void indic_progress(double frac, int width);

/* Pass this as fraction to show activity when the amount of work is unknown. */
#define INDIC_PROGRESS_INDETERMINATE (-1.0)

/* Options for indic_progress_update_ex().  Width 0 fits the terminal. */
typedef struct indic_progress_options {
    int width;
    int show_elapsed;
    int show_eta;
} indic_progress_options;

#define INDIC_PROGRESS_OPTIONS_INIT { 0, 1, 1 }

void indic_progress_update(const char *label, double fraction);
void indic_progress_update_ex(const char *label, double fraction,
                              const indic_progress_options *options);
void indic_progress_bytes(const char *label,
                          unsigned long long done_bytes,
                          unsigned long long total_bytes);
void indic_progress_bytes_ex(const char *label,
                             unsigned long long done_bytes,
                             unsigned long long total_bytes,
                             const indic_progress_options *options);
void indic_progress_reset(void);
void indic_context_progress_update(indic_context *context, const char *label,
                                   double fraction);
void indic_context_progress_update_ex(indic_context *context, const char *label,
                                      double fraction,
                                      const indic_progress_options *options);
void indic_context_progress_bytes(indic_context *context, const char *label,
                                  unsigned long long done_bytes,
                                  unsigned long long total_bytes);
void indic_context_progress_bytes_ex(indic_context *context,
                                     const char *label,
                                     unsigned long long done_bytes,
                                     unsigned long long total_bytes,
                                     const indic_progress_options *options);
void indic_context_progress_reset(indic_context *context);

// Spinner
typedef enum indic_spinner_style {
    INDIC_SPINNER_LINE = 0,
    INDIC_SPINNER_BRAILLE,
    INDIC_SPINNER_DOTS,
    INDIC_SPINNER_PULSE,
    INDIC_SPINNER_BOUNCING,
    INDIC_SPINNER_CUSTOM
} indic_spinner_style;

char indic_spinner_frame(int tick);
const char *indic_spinner_frame_str(indic_spinner_style style, int tick);

int indic_context_spinner_set_style(indic_context *context,
                                    indic_spinner_style style);
int indic_context_spinner_set_frames(indic_context *context,
                                     const char *const *frames, size_t count);
void indic_context_spinner_set_fps(indic_context *context, int fps);
void indic_context_spinner_tick(indic_context *context, const char *msg);
void indic_context_spinner_done(indic_context *context, const char *msg);
void indic_context_spinner_fail(indic_context *context, const char *msg);
void indic_context_spinner_warn(indic_context *context, const char *msg);

int indic_spinner_set_style(indic_spinner_style style);
int indic_spinner_set_frames(const char *const *frames, size_t count);
void indic_spinner_set_fps(int fps);
void indic_spinner_tick(const char *msg);
void indic_spinner_done(const char *msg);
void indic_spinner_fail(const char *msg);
void indic_spinner_warn(const char *msg);

// Multi-line progress & spinner manager
typedef struct indic_multi indic_multi;
typedef int indic_multi_slot;

#define INDIC_MULTI_INVALID_SLOT (-1)

indic_multi *indic_multi_create(indic_context *context);
void indic_multi_destroy(indic_multi *multi);
indic_multi_slot indic_multi_add(indic_multi *multi, const char *initial_line);
int indic_multi_remove(indic_multi *multi, indic_multi_slot slot);
void indic_multi_progress_update(indic_multi *multi, indic_multi_slot slot,
                                 const char *label, double fraction);
void indic_multi_progress_update_ex(indic_multi *multi, indic_multi_slot slot,
                                    const char *label, double fraction,
                                    const indic_progress_options *options);
void indic_multi_progress_bytes(indic_multi *multi, indic_multi_slot slot,
                                const char *label,
                                unsigned long long done_bytes,
                                unsigned long long total_bytes);
void indic_multi_progress_bytes_ex(indic_multi *multi,
                                   indic_multi_slot slot,
                                   const char *label,
                                   unsigned long long done_bytes,
                                   unsigned long long total_bytes,
                                   const indic_progress_options *options);
void indic_multi_progress_reset(indic_multi *multi, indic_multi_slot slot);
int indic_multi_spinner_set_style(indic_multi *multi, indic_multi_slot slot,
                                  indic_spinner_style style);
int indic_multi_spinner_set_frames(indic_multi *multi, indic_multi_slot slot,
                                   const char *const *frames, size_t count);
void indic_multi_spinner_tick(indic_multi *multi, indic_multi_slot slot,
                              const char *msg);
void indic_multi_spinner_done(indic_multi *multi, indic_multi_slot slot,
                              const char *msg);
void indic_multi_spinner_fail(indic_multi *multi, indic_multi_slot slot,
                              const char *msg);
void indic_multi_spinner_warn(indic_multi *multi, indic_multi_slot slot,
                              const char *msg);
void indic_multi_println(indic_multi *multi, const char *msg);
void indic_multi_finish(indic_multi *multi);

// Status logging (clears active spinner/progress line and re-renders below)
void indic_context_log_info(indic_context *context, const char *fmt, ...);
void indic_context_log_warn(indic_context *context, const char *fmt, ...);
void indic_context_log_error(indic_context *context, const char *fmt, ...);
void indic_context_log_ok(indic_context *context, const char *fmt, ...);

void indic_log_info(const char *fmt, ...);
void indic_log_warn(const char *fmt, ...);
void indic_log_error(const char *fmt, ...);
void indic_log_ok(const char *fmt, ...);

// Layout primitives
void indic_context_hr(indic_context *context, const char *title);
void indic_hr(const char *title);
void indic_context_kv(indic_context *context, const char *const *keys,
                      const char *const *values, size_t count);
void indic_kv(const char *const *keys, const char *const *values,
              size_t count);
void indic_context_table(indic_context *context, const char *const *headers,
                         const char *const *rows, size_t num_rows,
                         size_t num_cols);
void indic_table(const char *const *headers, const char *const *rows,
                 size_t num_rows, size_t num_cols);

// Interactive prompts
int indic_context_confirm(indic_context *context, const char *prompt,
                          int default_yes);
int indic_confirm(const char *prompt, int default_yes);
int indic_context_prompt_secret(indic_context *context, const char *prompt,
                                char *buf, size_t buf_size);
int indic_prompt_secret(const char *prompt, char *buf, size_t buf_size);

#ifdef __cplusplus
}
#endif

#if defined(__cplusplus) && !defined(INDIC_NO_CPP_WRAPPERS)
namespace indic {

class Context {
public:
    explicit Context(FILE *output = stdout,
                     unsigned flags = INDIC_FLAG_DEFAULT,
                     bool auto_init = true)
        : ctx_(indic_context_create(output)) {
        if (ctx_) {
            if (flags != INDIC_FLAG_DEFAULT)
                indic_context_set_flags(ctx_, flags);
            if (auto_init)
                indic_context_init(ctx_);
        }
    }

    ~Context() {
        if (ctx_) {
            indic_context_destroy(ctx_);
            ctx_ = NULL;
        }
    }

    indic_context *get() const { return ctx_; }
    operator indic_context *() const { return ctx_; }
    bool valid() const { return ctx_ != NULL; }

    int init() { return ctx_ ? indic_context_init(ctx_) : 0; }
    int set_flags(unsigned flags) {
        return ctx_ ? indic_context_set_flags(ctx_, flags) : -1;
    }
    int set_output(FILE *output) {
        return ctx_ ? indic_context_set_output(ctx_, output) : -1;
    }
    int term_width() const {
        return ctx_ ? indic_context_term_width(ctx_) : indic_term_width();
    }

private:
    indic_context *ctx_;
    Context(const Context &);
    Context &operator=(const Context &);
};

class CursorGuard {
public:
    explicit CursorGuard(indic_context *ctx = NULL)
        : ctx_(ctx), dismissed_(false) {
        if (ctx_)
            indic_context_cursor_hide(ctx_);
        else
            indic_cursor_hide();
    }

    explicit CursorGuard(const Context &ctx)
        : ctx_(ctx.get()), dismissed_(false) {
        if (ctx_)
            indic_context_cursor_hide(ctx_);
        else
            indic_cursor_hide();
    }

    ~CursorGuard() { show(); }

    void show() {
        if (!dismissed_) {
            if (ctx_)
                indic_context_cursor_show(ctx_);
            else
                indic_cursor_show();
            dismissed_ = true;
        }
    }

    void release() { dismissed_ = true; }

private:
    indic_context *ctx_;
    bool dismissed_;
    CursorGuard(const CursorGuard &);
    CursorGuard &operator=(const CursorGuard &);
};

class Spinner {
public:
    explicit Spinner(const char *done_msg = "done",
                     indic_spinner_style style = INDIC_SPINNER_LINE)
        : ctx_(NULL), done_msg_(done_msg), finished_(false) {
        indic_spinner_set_style(style);
    }

    explicit Spinner(indic_context *ctx,
                     const char *done_msg = "done",
                     indic_spinner_style style = INDIC_SPINNER_LINE)
        : ctx_(ctx), done_msg_(done_msg), finished_(false) {
        if (ctx_)
            indic_context_spinner_set_style(ctx_, style);
        else
            indic_spinner_set_style(style);
    }

    explicit Spinner(const Context &ctx,
                     const char *done_msg = "done",
                     indic_spinner_style style = INDIC_SPINNER_LINE)
        : ctx_(ctx.get()), done_msg_(done_msg), finished_(false) {
        if (ctx_)
            indic_context_spinner_set_style(ctx_, style);
        else
            indic_spinner_set_style(style);
    }

    ~Spinner() {
        if (!finished_) done(done_msg_);
    }

    void tick(const char *msg) {
        if (ctx_)
            indic_context_spinner_tick(ctx_, msg);
        else
            indic_spinner_tick(msg);
    }

    int set_style(indic_spinner_style style) {
        return ctx_ ? indic_context_spinner_set_style(ctx_, style)
                    : indic_spinner_set_style(style);
    }

    int set_frames(const char *const *frames, size_t count) {
        return ctx_ ? indic_context_spinner_set_frames(ctx_, frames, count)
                    : indic_spinner_set_frames(frames, count);
    }

    void set_fps(int fps) {
        if (ctx_)
            indic_context_spinner_set_fps(ctx_, fps);
        else
            indic_spinner_set_fps(fps);
    }

    void done(const char *msg = NULL) {
        const char *text = msg ? msg : done_msg_;
        finished_ = true;
        if (ctx_)
            indic_context_spinner_done(ctx_, text);
        else
            indic_spinner_done(text);
    }

    void fail(const char *msg = NULL) {
        const char *text = msg ? msg : done_msg_;
        finished_ = true;
        if (ctx_)
            indic_context_spinner_fail(ctx_, text);
        else
            indic_spinner_fail(text);
    }

    void warn(const char *msg = NULL) {
        const char *text = msg ? msg : done_msg_;
        finished_ = true;
        if (ctx_)
            indic_context_spinner_warn(ctx_, text);
        else
            indic_spinner_warn(text);
    }

private:
    indic_context *ctx_;
    const char *done_msg_;
    bool finished_;
    Spinner(const Spinner &);
    Spinner &operator=(const Spinner &);
};

class ProgressBar {
public:
    explicit ProgressBar(const char *label = NULL, indic_context *ctx = NULL)
        : ctx_(ctx), label_(label), has_options_(false), active_(false) {
        indic_progress_options def = INDIC_PROGRESS_OPTIONS_INIT;
        options_ = def;
    }

    ProgressBar(const char *label, const indic_progress_options &options,
                indic_context *ctx = NULL)
        : ctx_(ctx), label_(label), options_(options),
          has_options_(true), active_(false) {}

    explicit ProgressBar(const Context &ctx, const char *label = NULL)
        : ctx_(ctx.get()), label_(label), has_options_(false), active_(false) {
        indic_progress_options def = INDIC_PROGRESS_OPTIONS_INIT;
        options_ = def;
    }

    ~ProgressBar() {
        if (active_) reset();
    }

    void update(double fraction) { update(label_, fraction); }

    void update(const char *label, double fraction) {
        const indic_progress_options *opts = has_options_ ? &options_ : NULL;
        active_ = fraction < 1.0;
        if (ctx_)
            indic_context_progress_update_ex(ctx_, label, fraction, opts);
        else
            indic_progress_update_ex(label, fraction, opts);
    }

    void bytes(unsigned long long done_bytes, unsigned long long total_bytes) {
        bytes(label_, done_bytes, total_bytes);
    }

    void bytes(const char *label, unsigned long long done_bytes,
               unsigned long long total_bytes) {
        const indic_progress_options *opts = has_options_ ? &options_ : NULL;
        active_ = (total_bytes == 0ULL || done_bytes < total_bytes);
        if (ctx_)
            indic_context_progress_bytes_ex(ctx_, label, done_bytes,
                                            total_bytes, opts);
        else
            indic_progress_bytes_ex(label, done_bytes, total_bytes, opts);
    }

    void reset() {
        active_ = false;
        if (ctx_)
            indic_context_progress_reset(ctx_);
        else
            indic_progress_reset();
    }

private:
    indic_context *ctx_;
    const char *label_;
    indic_progress_options options_;
    bool has_options_;
    bool active_;
    ProgressBar(const ProgressBar &);
    ProgressBar &operator=(const ProgressBar &);
};

} /* namespace indic */
#endif /* __cplusplus && !INDIC_NO_CPP_WRAPPERS */

#endif /* INDIC_H */

/*
 * Define INDIC_IMPLEMENTATION in exactly one translation unit before this
 * header.  That translation unit owns the library state and function bodies.
 */
#ifdef INDIC_IMPLEMENTATION
#ifndef INDIC_IMPLEMENTATION_INCLUDED
#define INDIC_IMPLEMENTATION_INCLUDED

#define INDIC__STACK_LINE 256

#ifdef __cplusplus
extern "C" {
#endif

#define INDIC__SPINNER_DEFAULT_INTERVAL (1.0 / 20.0)

struct indic__bar_state {
    int active;
    int tick;
    double started_at;
    double last_at;
    unsigned long long last_bytes;
    double ema_rate;
    int has_ema;
};

struct indic__spinner_state {
    int tick;
    int active;
    double last_at;
    double interval; /* 0.0 = default (20 FPS), < 0.0 = unthrottled */
    indic_spinner_style style;
    char **custom_frames;
    size_t custom_count;
};

struct indic_context {
    FILE *output;
    int ansi_on;
    volatile sig_atomic_t color_on;
    int initialized;
    unsigned flags;
    volatile sig_atomic_t cursor_hidden;
    struct indic__spinner_state spinner;
    struct indic__bar_state progress;
    char *active_line;
    size_t active_line_len;
    size_t active_line_cap;
    char color_ring[8][24];
    unsigned color_ring_idx;
    volatile int lock;
};


static volatile int indic__output_lock = 0;
static struct indic_context indic__default_context = {
    NULL, 0, 0, 0, INDIC_FLAG_DEFAULT, 0,
    { 0, 0, 0.0, 0.0, INDIC_SPINNER_LINE, NULL, 0 },
    { 0, 0, 0.0, 0.0, 0ULL, 0.0, 0 },
    NULL, 0, 0,
    {{0}}, 0, 0
};
static int indic__default_cleanup_registered = 0;
#ifdef _WIN32
static HANDLE indic__default_console = NULL;
#else
static volatile sig_atomic_t indic__output_fd = -1;
#endif

static void indic__lock(volatile int *lock) {
#ifdef _WIN32
    while (InterlockedCompareExchange((volatile LONG *)lock, 1, 0) != 0)
        Sleep(0);
#else
    while (__sync_lock_test_and_set(lock, 1))
        sched_yield();
#endif
}

static void indic__unlock(volatile int *lock) {
#ifdef _WIN32
    InterlockedExchange((volatile LONG *)lock, 0);
#else
    __sync_lock_release(lock);
#endif
}

static FILE *indic__output_stream(const indic_context *context) {
    return context && context->output ? context->output : stdout;
}

#ifdef _WIN32
/* QueryPerformanceFrequency() only changes if the machine is rebooted, but
 * the first call still needs to be published safely: a second thread must
 * not observe a partially written value. The ready flag is read and written
 * with interlocked operations, which are full barriers. */
static LARGE_INTEGER indic__frequency;
static volatile LONG indic__frequency_ready;
static volatile int indic__frequency_lock;

static void indic__ensure_frequency(void) {
    if (InterlockedCompareExchange(&indic__frequency_ready, 1, 1)) return;
    indic__lock(&indic__frequency_lock);
    if (!indic__frequency_ready) {
        LARGE_INTEGER frequency;
        frequency.QuadPart = 0;
        if (QueryPerformanceFrequency(&frequency) && frequency.QuadPart) {
            indic__frequency = frequency;
            InterlockedExchange(&indic__frequency_ready, 1);
        }
    }
    indic__unlock(&indic__frequency_lock);
}
#endif

static double indic__now(void) {
#ifdef _WIN32
    LARGE_INTEGER counter;
    indic__ensure_frequency();
    QueryPerformanceCounter(&counter);
    return indic__frequency.QuadPart
               ? (double)counter.QuadPart / (double)indic__frequency.QuadPart
               : 0.0;
#else
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) return 0.0;
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1000000000.0;
#endif
}

static void indic__cleanup_context(indic_context *context) {
    if (!context) return;
    indic__lock(&context->lock);
    if (context->ansi_on) {
        indic__lock(&indic__output_lock);
        if (context->cursor_hidden) {
            fputs("\033[?25h", indic__output_stream(context));
            context->cursor_hidden = 0;
        }
        if (context->color_on) fputs(INDIC_RESET, indic__output_stream(context));
        fflush(indic__output_stream(context));
        indic__unlock(&indic__output_lock);
    }
    indic__unlock(&context->lock);
}

static void indic__spinner_free_custom(struct indic__spinner_state *sp);

static void indic__default_cleanup(void) {
    indic__cleanup_context(&indic__default_context);
    indic__spinner_free_custom(&indic__default_context.spinner);
    free(indic__default_context.active_line);
    indic__default_context.active_line = NULL;
    indic__default_context.active_line_len = 0;
    indic__default_context.active_line_cap = 0;
}

#ifdef _WIN32
/* Console control handlers run on a separate thread.  Write directly to the
 * cached console handle so cleanup does not depend on CRT or stdio state. */
static BOOL WINAPI indic__on_console_ctrl(DWORD ctrl_type) {
    DWORD written;
    (void)ctrl_type;
    if (indic__default_console) {
        static const char cleanup[] = "\033[?25h" INDIC_RESET;
        (void)WriteFile(indic__default_console, cleanup,
                        (DWORD)(sizeof cleanup - 1), &written, NULL);
    }
    return FALSE; /* Let the default handler terminate the process. */
}
#else
/* This handler may only use async-signal-safe functions: write(2),
 * signal(2), raise(3), and _exit(2).  Restore the default action and re-raise
 * so wait status still reports termination by the original signal rather than
 * a normal exit with status 128 + sig. */
static void indic__on_termination(int sig) {
    int saved_errno = errno;
    if (indic__output_fd >= 0) {
        if (indic__default_context.cursor_hidden) {
            (void)write(indic__output_fd, "\033[?25h", 6);
            indic__default_context.cursor_hidden = 0;
        }
        if (indic__default_context.color_on)
            (void)write(indic__output_fd, INDIC_RESET, 4);
    }
    if (signal(sig, SIG_DFL) == SIG_ERR)
        _exit(128 + sig);
    if (raise(sig) == 0) {
        /* The signal is blocked while this handler runs, so a successful
         * raise leaves it pending until the handler returns. */
        errno = saved_errno;
        return;
    }
    _exit(128 + sig);
}
#endif

indic_context *indic_context_create(FILE *output) {
    indic_context *context;
    if (!output) return NULL;
    context = (indic_context *)calloc(1, sizeof *context);
    if (context) {
        context->output = output;
        context->flags = INDIC_FLAG_DEFAULT;
    }
    return context;
}

void indic_context_destroy(indic_context *context) {
    if (!context || context == &indic__default_context) return;
    indic__cleanup_context(context);
    indic__spinner_free_custom(&context->spinner);
    free(context->active_line);
    free(context);
}

int indic_context_set_output(indic_context *context, FILE *output) {
    int result = -1;
    if (!context || !output) return -1;
    indic__lock(&context->lock);
    if (!context->initialized) {
        context->output = output;
        result = 0;
    }
    indic__unlock(&context->lock);
    return result;
}

int indic_context_set_flags(indic_context *context, unsigned flags) {
    int result = -1;
    if (!context) return -1;
    indic__lock(&context->lock);
    if (!context->initialized) {
        context->flags = flags;
        result = 0;
    }
    indic__unlock(&context->lock);
    return result;
}

unsigned indic_context_get_flags(indic_context *context) {
    unsigned flags;
    if (!context) return INDIC_FLAG_NONE;
    indic__lock(&context->lock);
    flags = context->flags;
    indic__unlock(&context->lock);
    return flags;
}

int indic_context_init(indic_context *context) {
    FILE *output;
    const char *term;
    int terminal = 0;
    int force_tty, force_color;

    if (!context) return 0;
    indic__lock(&context->lock);
    if (context->initialized) {
        terminal = context->ansi_on;
        indic__unlock(&context->lock);
        return terminal;
    }
    context->initialized = 1;
    force_tty = (context->flags & INDIC_FLAG_FORCE_TTY) != 0;
    force_color = (context->flags & INDIC_FLAG_FORCE_COLOR) != 0;
    output = indic__output_stream(context);
    term = getenv("TERM");

    if ((force_tty || INDIC_ISATTY(output)) &&
        (force_tty || !term || strcmp(term, "dumb") != 0))
        terminal = 1;
#ifdef _WIN32
    if (terminal) {
        HANDLE h = (HANDLE)_get_osfhandle(_fileno(output));
        DWORD mode = 0;
        int is_console = h != INVALID_HANDLE_VALUE && GetConsoleMode(h, &mode);
        if (!is_console ||
            !SetConsoleMode(h, mode | 0x0004 /* VIRTUAL_TERMINAL_PROCESSING */)) {
            if (!force_tty) terminal = 0;
        } else {
            SetConsoleOutputCP(65001); /* UTF-8 */
        }
        if (context == &indic__default_context && terminal && is_console)
            indic__default_console = h;
    }
#endif
    context->ansi_on = terminal;
    context->color_on = !getenv("NO_COLOR") && (terminal || force_color);
    if (!context->ansi_on) {
        indic__unlock(&context->lock);
        return 0;
    }
#ifndef _WIN32
    if (context == &indic__default_context)
        indic__output_fd = fileno(output);
#endif
    indic__unlock(&context->lock);
    return 1;
}

const char *indic_context_style(indic_context *context, const char *s) {
    const char *result;
    if (!context) return "";
    indic__lock(&context->lock);
    result = context->color_on ? s : "";
    indic__unlock(&context->lock);
    return result;
}

static int indic__clamp_byte(int v) {
    if (v < 0) return 0;
    if (v > 255) return 255;
    return v;
}

static int indic__write_sgr_rgb(char *buf, size_t buf_size, int is_bg,
                                int r, int g, int b) {
    char tmp[24];
    int n;
    if (!buf || buf_size == 0) return -1;
    n = snprintf(tmp, sizeof tmp, "\033[%d;2;%d;%d;%dm",
                 is_bg ? 48 : 38,
                 indic__clamp_byte(r),
                 indic__clamp_byte(g),
                 indic__clamp_byte(b));
    if (n < 0 || (size_t)n >= buf_size) {
        buf[0] = '\0';
        return -1;
    }
    memcpy(buf, tmp, (size_t)n + 1);
    return 0;
}

static int indic__write_sgr_256(char *buf, size_t buf_size, int is_bg, int code) {
    char tmp[24];
    int n;
    if (!buf || buf_size == 0) return -1;
    n = snprintf(tmp, sizeof tmp, "\033[%d;5;%dm",
                 is_bg ? 48 : 38,
                 indic__clamp_byte(code));
    if (n < 0 || (size_t)n >= buf_size) {
        buf[0] = '\0';
        return -1;
    }
    memcpy(buf, tmp, (size_t)n + 1);
    return 0;
}

static const char *indic__context_ring_rgb(indic_context *context, int is_bg,
                                           int r, int g, int b) {
    char *slot;
    if (!context) return "";
    indic__lock(&context->lock);
    if (!context->color_on) {
        indic__unlock(&context->lock);
        return "";
    }
    slot = context->color_ring[context->color_ring_idx++ & 7u];
    (void)indic__write_sgr_rgb(slot, 24, is_bg, r, g, b);
    indic__unlock(&context->lock);
    return slot;
}

static const char *indic__context_ring_256(indic_context *context, int is_bg,
                                           int code) {
    char *slot;
    if (!context) return "";
    indic__lock(&context->lock);
    if (!context->color_on) {
        indic__unlock(&context->lock);
        return "";
    }
    slot = context->color_ring[context->color_ring_idx++ & 7u];
    (void)indic__write_sgr_256(slot, 24, is_bg, code);
    indic__unlock(&context->lock);
    return slot;
}

const char *indic_context_rgb(indic_context *context, int r, int g, int b) {
    return indic__context_ring_rgb(context, 0, r, g, b);
}

const char *indic_context_bg_rgb(indic_context *context, int r, int g, int b) {
    return indic__context_ring_rgb(context, 1, r, g, b);
}

const char *indic_context_color256(indic_context *context, int code) {
    return indic__context_ring_256(context, 0, code);
}

const char *indic_context_bg_color256(indic_context *context, int code) {
    return indic__context_ring_256(context, 1, code);
}

int indic_context_rgb_str(indic_context *context, char *buf, size_t buf_size,
                          int r, int g, int b) {
    int color_on;
    if (!buf || buf_size == 0) return -1;
    if (!context) {
        buf[0] = '\0';
        return 0;
    }
    indic__lock(&context->lock);
    color_on = context->color_on != 0;
    indic__unlock(&context->lock);
    if (!color_on) {
        buf[0] = '\0';
        return 0;
    }
    return indic__write_sgr_rgb(buf, buf_size, 0, r, g, b);
}

int indic_context_bg_rgb_str(indic_context *context, char *buf, size_t buf_size,
                             int r, int g, int b) {
    int color_on;
    if (!buf || buf_size == 0) return -1;
    if (!context) {
        buf[0] = '\0';
        return 0;
    }
    indic__lock(&context->lock);
    color_on = context->color_on != 0;
    indic__unlock(&context->lock);
    if (!color_on) {
        buf[0] = '\0';
        return 0;
    }
    return indic__write_sgr_rgb(buf, buf_size, 1, r, g, b);
}

int indic_context_color256_str(indic_context *context, char *buf,
                               size_t buf_size, int code) {
    int color_on;
    if (!buf || buf_size == 0) return -1;
    if (!context) {
        buf[0] = '\0';
        return 0;
    }
    indic__lock(&context->lock);
    color_on = context->color_on != 0;
    indic__unlock(&context->lock);
    if (!color_on) {
        buf[0] = '\0';
        return 0;
    }
    return indic__write_sgr_256(buf, buf_size, 0, code);
}

int indic_context_bg_color256_str(indic_context *context, char *buf,
                                  size_t buf_size, int code) {
    int color_on;
    if (!buf || buf_size == 0) return -1;
    if (!context) {
        buf[0] = '\0';
        return 0;
    }
    indic__lock(&context->lock);
    color_on = context->color_on != 0;
    indic__unlock(&context->lock);
    if (!color_on) {
        buf[0] = '\0';
        return 0;
    }
    return indic__write_sgr_256(buf, buf_size, 1, code);
}

static int indic__vprintf_stream(indic_context *context, FILE *out,
                                 const char *style, const char *fmt,
                                 va_list ap) {
    char stack_buf[INDIC__STACK_LINE];
    char *msg = stack_buf;
    va_list ap_copy;
    int len, color_on;

    if (!context || !out || !fmt) return -1;

    va_copy(ap_copy, ap);
    len = vsnprintf(stack_buf, sizeof stack_buf, fmt, ap_copy);
    va_end(ap_copy);
    if (len < 0) return -1;

    if ((size_t)len >= sizeof stack_buf) {
        msg = (char *)malloc((size_t)len + 1);
        if (!msg) return -1;
        va_copy(ap_copy, ap);
        len = vsnprintf(msg, (size_t)len + 1, fmt, ap_copy);
        va_end(ap_copy);
        if (len < 0) {
            free(msg);
            return -1;
        }
    }

    indic__lock(&context->lock);
    color_on = context->color_on != 0;
    indic__unlock(&context->lock);

    indic__lock(&indic__output_lock);
    if (color_on && style && *style) {
        fputs(style, out);
        fwrite(msg, 1, (size_t)len, out);
        fputs(INDIC_RESET, out);
    } else {
        fwrite(msg, 1, (size_t)len, out);
    }
    fflush(out);
    indic__unlock(&indic__output_lock);

    if (msg != stack_buf) free(msg);
    return len;
}

int indic_context_vprintf(indic_context *context, const char *style,
                          const char *fmt, va_list ap) {
    FILE *out;
    if (!context || !fmt) return -1;
    indic__lock(&context->lock);
    out = indic__output_stream(context);
    indic__unlock(&context->lock);
    return indic__vprintf_stream(context, out, style, fmt, ap);
}

int indic_context_printf(indic_context *context, const char *style,
                         const char *fmt, ...) {
    va_list ap;
    int res;
    va_start(ap, fmt);
    res = indic_context_vprintf(context, style, fmt, ap);
    va_end(ap);
    return res;
}

void indic_context_cursor_hide(indic_context *context) {
    if (!context) return;
    indic__lock(&context->lock);
    if (context->ansi_on) {
        indic__lock(&indic__output_lock);
        fputs("\033[?25l", indic__output_stream(context));
        fflush(indic__output_stream(context));
        indic__unlock(&indic__output_lock);
        context->cursor_hidden = 1;
    }
    indic__unlock(&context->lock);
}

void indic_context_cursor_show(indic_context *context) {
    if (!context) return;
    indic__lock(&context->lock);
    if (context->ansi_on) {
        indic__lock(&indic__output_lock);
        fputs("\033[?25h", indic__output_stream(context));
        fflush(indic__output_stream(context));
        indic__unlock(&indic__output_lock);
        context->cursor_hidden = 0;
    }
    indic__unlock(&context->lock);
}

static int indic__env_term_width(void) {
    const char *cols = getenv("COLUMNS");
    char *end = NULL;
    long parsed;

    if (!cols) return 0;
    while (*cols == ' ' || *cols == '\t') cols++;
    if (*cols == '\0') return 0;
    parsed = strtol(cols, &end, 10);
    while (*end == ' ' || *end == '\t') end++;
    if (end == cols || *end != '\0' || parsed <= 0 || parsed > 10000)
        return 0;
    return (int)parsed;
}

static int indic__context_term_width_locked(const indic_context *context) {
    int width = 0;
#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO i;
    HANDLE h = (HANDLE)_get_osfhandle(_fileno(indic__output_stream(context)));
    if (h != INVALID_HANDLE_VALUE && GetConsoleScreenBufferInfo(h, &i))
        width = i.srWindow.Right - i.srWindow.Left + 1;
#else
    struct winsize w;
    if (ioctl(fileno(indic__output_stream(context)), TIOCGWINSZ, &w) == 0 && w.ws_col > 0)
        width = w.ws_col;
#endif
    if (width <= 0) width = indic__env_term_width();
    return width > 0 ? width : 80;
}

static int indic__context_term_rows_locked(const indic_context *context) {
    int rows = 0;
#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO i;
    HANDLE h = (HANDLE)_get_osfhandle(_fileno(indic__output_stream(context)));
    if (h != INVALID_HANDLE_VALUE && GetConsoleScreenBufferInfo(h, &i))
        rows = i.srWindow.Bottom - i.srWindow.Top + 1;
#else
    struct winsize w;
    if (ioctl(fileno(indic__output_stream(context)), TIOCGWINSZ, &w) == 0 && w.ws_row > 0)
        rows = w.ws_row;
#endif
    return rows > 0 ? rows : 24;
}

int indic_context_term_width(indic_context *context) {
    int width;
    if (!context) {
        width = indic__env_term_width();
        return width > 0 ? width : 80;
    }
    indic__lock(&context->lock);
    width = indic__context_term_width_locked(context);
    indic__unlock(&context->lock);
    return width;
}

int indic_set_output(FILE *output) {
    return indic_context_set_output(&indic__default_context, output);
}

int indic_set_flags(unsigned flags) {
    return indic_context_set_flags(&indic__default_context, flags);
}

unsigned indic_get_flags(void) {
    return indic_context_get_flags(&indic__default_context);
}

int indic_init(void) {
    int result = indic_context_init(&indic__default_context);
    indic__lock(&indic__output_lock);
    if (!indic__default_cleanup_registered) {
        indic__default_cleanup_registered = 1;
        atexit(indic__default_cleanup);
#ifdef _WIN32
        if (indic__default_console)
            (void)SetConsoleCtrlHandler(indic__on_console_ctrl, TRUE);
#else
        if (indic__output_fd >= 0) {
            (void)signal(SIGINT, indic__on_termination);
            (void)signal(SIGTERM, indic__on_termination);
        }
#endif
    }
    indic__unlock(&indic__output_lock);
    return result;
}

const char *indic_style(const char *s) {
    return indic_context_style(&indic__default_context, s);
}

const char *indic_rgb(int r, int g, int b) {
    return indic_context_rgb(&indic__default_context, r, g, b);
}

const char *indic_bg_rgb(int r, int g, int b) {
    return indic_context_bg_rgb(&indic__default_context, r, g, b);
}

const char *indic_color256(int code) {
    return indic_context_color256(&indic__default_context, code);
}

const char *indic_bg_color256(int code) {
    return indic_context_bg_color256(&indic__default_context, code);
}

int indic_rgb_str(char *buf, size_t buf_size, int r, int g, int b) {
    return indic_context_rgb_str(&indic__default_context, buf, buf_size, r, g, b);
}

int indic_bg_rgb_str(char *buf, size_t buf_size, int r, int g, int b) {
    return indic_context_bg_rgb_str(&indic__default_context, buf, buf_size, r, g, b);
}

int indic_color256_str(char *buf, size_t buf_size, int code) {
    return indic_context_color256_str(&indic__default_context, buf, buf_size, code);
}

int indic_bg_color256_str(char *buf, size_t buf_size, int code) {
    return indic_context_bg_color256_str(&indic__default_context, buf, buf_size, code);
}

int indic_vprintf(const char *style, const char *fmt, va_list ap) {
    return indic_context_vprintf(&indic__default_context, style, fmt, ap);
}

int indic_printf(const char *style, const char *fmt, ...) {
    va_list ap;
    int res;
    va_start(ap, fmt);
    res = indic_vprintf(style, fmt, ap);
    va_end(ap);
    return res;
}

int indic_eprintf(const char *style, const char *fmt, ...) {
    va_list ap;
    int res;
    va_start(ap, fmt);
    res = indic__vprintf_stream(&indic__default_context, stderr, style, fmt, ap);
    va_end(ap);
    return res;
}

void indic_cursor_hide(void) { indic_context_cursor_hide(&indic__default_context); }
void indic_cursor_show(void) { indic_context_cursor_show(&indic__default_context); }
int indic_term_width(void) { return indic_context_term_width(&indic__default_context); }

static const char *indic__progress_glyph(unsigned flags, int filled) {
    if (flags & INDIC_FLAG_ASCII) return filled ? "#" : "-";
    return filled ? "\xE2\x96\x88" : "\xE2\x96\x91";
}

static char *indic__render_bar_cells(char *p, double frac, int width,
                                     unsigned flags) {
    static const char *const partials[7] = {
        "\xE2\x96\x8F", /* 1/8 ▏ */
        "\xE2\x96\x8E", /* 2/8 ▎ */
        "\xE2\x96\x8D", /* 3/8 ▍ */
        "\xE2\x96\x8C", /* 4/8 ▌ */
        "\xE2\x96\x8B", /* 5/8 ▋ */
        "\xE2\x96\x8A", /* 6/8 ▊ */
        "\xE2\x96\x89"  /* 7/8 ▉ */
    };
    int total_eighths = (int)(frac * (double)width * 8.0 + 0.5);
    int full_cells = total_eighths / 8;
    int rem_eighths = total_eighths % 8;
    int ascii = (flags & INDIC_FLAG_ASCII) != 0;
    int i;

    for (i = 0; i < width; i++) {
        const char *s;
        size_t n;
        if (i < full_cells) {
            s = indic__progress_glyph(flags, 1);
        } else if (i == full_cells && rem_eighths > 0) {
            s = ascii ? indic__progress_glyph(flags, rem_eighths >= 4)
                      : partials[rem_eighths - 1];
        } else {
            s = indic__progress_glyph(flags, 0);
        }
        n = strlen(s);
        memcpy(p, s, n);
        p += n;
    }
    return p;
}

static unsigned indic__default_flags(void) {
    unsigned flags;
    indic__lock(&indic__default_context.lock);
    flags = indic__default_context.flags;
    indic__unlock(&indic__default_context.lock);
    return flags;
}

static size_t indic__progress_str_size(int width, unsigned flags) {
    const size_t glyph_bytes = (flags & INDIC_FLAG_ASCII) ? 1u : 3u;
    size_t bar_width;

    if (width < 1) width = 1;
    bar_width = (size_t)width;
    /* '[' + glyphs + "] 100%" + NUL */
    if (bar_width > ((size_t)-1 - 8) / glyph_bytes) return 0;
    return 8 + bar_width * glyph_bytes;
}

size_t indic_progress_str_size(int width) {
    return indic__progress_str_size(width, indic__default_flags());
}

static int indic__progress_str(char *buf, size_t buf_size, double frac,
                               int width, unsigned flags) {
    char *p;
    size_t needed;

    if (buf && buf_size) buf[0] = '\0';
    needed = indic__progress_str_size(width, flags);
    if (!buf || !needed || buf_size < needed) return -1;

    p = buf;
    if (width < 1) width = 1;
    if (frac != frac || frac < 0) frac = 0; /* NaN and negative values */
    if (frac > 1) frac = 1;
    *p++ = '[';
    p = indic__render_bar_cells(p, frac, width, flags);
    snprintf(p, buf_size - (size_t)(p - buf), "] %3d%%",
             (int)(frac * 100 + 0.5));
    return 0;
}

int indic_progress_str(char *buf, size_t buf_size, double frac, int width) {
    return indic__progress_str(buf, buf_size, frac, width,
                               indic__default_flags());
}

void indic_context_progress(indic_context *context, double frac, int width) {
    char stack_buf[INDIC__STACK_LINE];
    char *buf = stack_buf;
    size_t buf_size;
    int term_width, max_cols, max_bar;
    if (!context) return;
    indic__lock(&context->lock);
    term_width = indic__context_term_width_locked(context);
    max_cols = term_width > 1 ? term_width - 1 : 1;
    max_bar = max_cols > 7 ? max_cols - 7 : 1;
    if (width <= 0) {
        width = max_bar > 50 ? 50 : max_bar;
    } else if (context->ansi_on && width > max_bar) {
        width = max_bar;
    }
    buf_size = indic__progress_str_size(width, context->flags);
    if (!buf_size) {
        indic__unlock(&context->lock);
        return;
    }
    if (buf_size > sizeof stack_buf) {
        buf = (char *)malloc(buf_size);
        if (!buf) {
            indic__unlock(&context->lock);
            return;
        }
    }
    if (indic__progress_str(buf, buf_size, frac, width, context->flags) != 0) {
        if (buf != stack_buf) free(buf);
        indic__unlock(&context->lock);
        return;
    }
    indic__lock(&indic__output_lock);
    if (context->ansi_on) {
        fprintf(indic__output_stream(context), "\r\033[K%s", buf);
        fflush(indic__output_stream(context));
        if (frac >= 1.0) fputc('\n', indic__output_stream(context));
    } else if (frac >= 1.0) {
        fprintf(indic__output_stream(context), "%s\n", buf);
    }
    indic__unlock(&indic__output_lock);
    indic__unlock(&context->lock);
    if (buf != stack_buf) free(buf);
}

void indic_progress(double frac, int width) {
    indic_context_progress(&indic__default_context, frac, width);
}

static void indic__format_duration(char *buf, size_t buf_size, double seconds) {
    unsigned long long total;
    if (seconds != seconds || seconds < 0.0) seconds = 0.0;
    total = (unsigned long long)(seconds + 0.5);
    snprintf(buf, buf_size, "%02llu:%02llu:%02llu",
             total / 3600ULL, (total / 60ULL) % 60ULL, total % 60ULL);
}

static void indic__bar_reset(struct indic__bar_state *bar) {
    bar->active = 0;
    bar->tick = 0;
    bar->started_at = 0.0;
    bar->last_at = 0.0;
    bar->last_bytes = 0ULL;
    bar->ema_rate = 0.0;
    bar->has_ema = 0;
}

static void indic__context_set_active_line(indic_context *context,
                                           const char *line, size_t len) {
    if (!line || len == 0) {
        context->active_line_len = 0;
        return;
    }
    if (len + 1 > context->active_line_cap) {
        size_t new_cap = context->active_line_cap ? context->active_line_cap : 128;
        char *grown;
        while (new_cap < len + 1) {
            if (new_cap > (size_t)-1 / 2) {
                new_cap = len + 1;
                break;
            }
            new_cap *= 2;
        }
        grown = (char *)realloc(context->active_line, new_cap);
        if (!grown) {
            context->active_line_len = 0;
            return;
        }
        context->active_line = grown;
        context->active_line_cap = new_cap;
    }
    memcpy(context->active_line, line, len);
    context->active_line[len] = '\0';
    context->active_line_len = len;
}

static void indic__context_progress_reset_locked(indic_context *context) {
    indic__bar_reset(&context->progress);
    context->active_line_len = 0;
}

void indic_context_progress_reset(indic_context *context) {
    if (!context) return;
    indic__lock(&context->lock);
    indic__context_progress_reset_locked(context);
    indic__unlock(&context->lock);
}

void indic_progress_reset(void) {
    indic_context_progress_reset(&indic__default_context);
}

void indic_context_progress_update(indic_context *context, const char *label,
                                   double fraction) {
    indic_context_progress_update_ex(context, label, fraction, NULL);
}

static size_t indic__label_cols(const char *s) {
    size_t cols = 0;
    const unsigned char *p = (const unsigned char *)s;
    if (!p) return 0;
    while (*p) {
        if ((*p & 0xC0) != 0x80) cols++;
        p++;
    }
    return cols;
}

static size_t indic__utf8_prefix_bytes(const char *s, size_t max_codepoints) {
    size_t cols = 0;
    const unsigned char *p = (const unsigned char *)s;
    if (!p || max_codepoints == 0) return 0;
    while (*p) {
        if ((*p & 0xC0) != 0x80) {
            if (cols == max_codepoints) break;
            cols++;
        }
        p++;
    }
    return (size_t)(p - (const unsigned char *)s);
}

static void indic__copy_sanitized(char *dst, const char *src, size_t len) {
    size_t i;
    for (i = 0; i < len; i++) {
        unsigned char c = (unsigned char)src[i];
        dst[i] = (c < 0x20 || c == 0x7F) ? ' ' : (char)c;
    }
}

static void indic__build_details(char *details, size_t details_size,
                                 int show_elapsed, int show_eta,
                                 double elapsed, double eta) {
    char elapsed_text[48], eta_text[48];
    details[0] = '\0';
    if (show_elapsed) {
        indic__format_duration(elapsed_text, sizeof elapsed_text, elapsed);
        snprintf(details + strlen(details), details_size - strlen(details),
                 " | elapsed %s", elapsed_text);
    }
    if (show_eta) {
        indic__format_duration(eta_text, sizeof eta_text, eta);
        snprintf(details + strlen(details), details_size - strlen(details),
                 " | eta %s", eta_text);
    }
}

static size_t indic__fit_label(const char *name, size_t label_cols,
                               int label_budget, size_t *prefix_bytes,
                               size_t *label_bytes, int *use_ellipsis,
                               size_t *sep_bytes) {
    *prefix_bytes = 0;
    *label_bytes = 0;
    *use_ellipsis = 0;
    *sep_bytes = 0;
    if (label_cols == 0 || label_budget <= 1) return 0;

    {
        size_t max_label_cols = (size_t)(label_budget - 1);
        if (label_cols <= max_label_cols) {
            *prefix_bytes = strlen(name);
            *label_bytes = *prefix_bytes;
            *sep_bytes = 1;
            return label_cols + 1;
        }
        if (max_label_cols >= 4) {
            *prefix_bytes = indic__utf8_prefix_bytes(name, max_label_cols - 3);
            *label_bytes = *prefix_bytes + 3;
            *use_ellipsis = 1;
            *sep_bytes = 1;
            return max_label_cols + 1;
        }
    }
    return 0;
}

struct indic__progress_bytes_info {
    unsigned long long done;
    unsigned long long total;
};

static void indic__format_bytes(char *buf, size_t buf_size, double bytes) {
    static const char *const units[5] = { "B", "KB", "MB", "GB", "TB" };
    int unit = 0;
    double val;

    if (bytes != bytes || bytes <= 0.0) {
        snprintf(buf, buf_size, "0 B");
        return;
    }
    if (bytes < 1024.0) {
        snprintf(buf, buf_size, "%llu B", (unsigned long long)(bytes + 0.5));
        return;
    }
    val = bytes;
    while (val >= 1024.0 && unit < 4) {
        val /= 1024.0;
        unit++;
    }
    snprintf(buf, buf_size, "%.1f %s", val, units[unit]);
}

static void indic__build_bytes_details(char *details, size_t details_size,
                                       int show_bytes, int show_rate,
                                       int show_eta,
                                       unsigned long long done_bytes,
                                       unsigned long long total_bytes,
                                       double rate, double eta) {
    char done_text[32], total_text[32], rate_text[32], eta_text[48];
    details[0] = '\0';
    if (!show_bytes) return;
    indic__format_bytes(done_text, sizeof done_text, (double)done_bytes);
    if (total_bytes > 0ULL) {
        indic__format_bytes(total_text, sizeof total_text, (double)total_bytes);
        snprintf(details, details_size, " | %s / %s", done_text, total_text);
    } else {
        snprintf(details, details_size, " | %s", done_text);
    }
    if (show_rate) {
        indic__format_bytes(rate_text, sizeof rate_text, rate);
        snprintf(details + strlen(details), details_size - strlen(details),
                 " | %s/s", rate_text);
    }
    if (show_eta) {
        indic__format_duration(eta_text, sizeof eta_text, eta);
        snprintf(details + strlen(details), details_size - strlen(details),
                 " | eta %s", eta_text);
    }
}

static void indic__update_bytes_ema(struct indic__bar_state *bar, double now,
                                    unsigned long long done_bytes) {
    double dt = now - bar->last_at;
    double dbytes = done_bytes >= bar->last_bytes
                        ? (double)(done_bytes - bar->last_bytes)
                        : 0.0;
    if (dt > 1e-6) {
        const double tau = 2.0; /* 2-second EMA time constant */
        double inst_rate = dbytes / dt;
        double alpha = dt / (tau + dt);
        if (!bar->has_ema) {
            bar->ema_rate = inst_rate;
            bar->has_ema = 1;
        } else {
            bar->ema_rate = alpha * inst_rate + (1.0 - alpha) * bar->ema_rate;
        }
        bar->last_at = now;
        bar->last_bytes = done_bytes;
    }
}

static char *indic__format_progress_line(
    struct indic__bar_state *bar, int ansi_on, unsigned flags, int term_width,
    const char *label, double fraction, const indic_progress_options *options,
    const struct indic__progress_bytes_info *bytes_info,
    char *stack_buf, size_t stack_size, int *out_complete, size_t *out_len) {
    const char *name = label ? label : "";
    char details[160];
    char *line = stack_buf, *p;
    size_t bar_size, line_size, details_bytes;
    size_t label_cols, label_prefix_bytes = 0, label_bytes = 0, sep_bytes = 0;
    int label_ellipsis = 0;
    int req_width = 0, bar_width = 0, show_elapsed = 1, show_eta = 1;
    int show_bytes = 1, show_rate = 1;
    int indeterminate, complete, i;
    double now, elapsed, rate = 0.0, eta = 0.0;

    if (options) {
        req_width = options->width;
        show_elapsed = options->show_elapsed != 0;
        show_eta = options->show_eta != 0;
    }
    if (bytes_info) {
        if (bytes_info->total == 0ULL) {
            fraction = INDIC_PROGRESS_INDETERMINATE;
        } else if (bytes_info->done >= bytes_info->total) {
            fraction = 1.0;
        } else {
            fraction = (double)bytes_info->done / (double)bytes_info->total;
        }
    }
    if (fraction != fraction) fraction = 0.0;
    indeterminate = fraction < 0.0;
    if (!indeterminate && fraction > 1.0) fraction = 1.0;

    now = indic__now();
    if (!bar->active) {
        bar->active = 1;
        bar->started_at = now;
        bar->last_at = now;
        bar->last_bytes = bytes_info ? bytes_info->done : 0ULL;
        bar->ema_rate = 0.0;
        bar->has_ema = 0;
    } else if (bytes_info) {
        indic__update_bytes_ema(bar, now, bytes_info->done);
    }
    elapsed = now - bar->started_at;
    if (elapsed < 0.0) elapsed = 0.0;
    if (indeterminate || fraction <= 0.0 || fraction >= 1.0) show_eta = 0;

    if (bytes_info) {
        if (bar->has_ema) {
            rate = bar->ema_rate;
        } else if (elapsed > 1e-6 && bytes_info->done > 0ULL) {
            rate = (double)bytes_info->done / elapsed;
        } else {
            show_rate = 0;
        }
        if (rate <= 0.0) show_eta = 0;
        if (show_eta) {
            double remaining = bytes_info->total > bytes_info->done
                                   ? (double)(bytes_info->total - bytes_info->done)
                                   : 0.0;
            eta = remaining / rate;
        }
        indic__build_bytes_details(details, sizeof details, show_bytes,
                                   show_rate, show_eta, bytes_info->done,
                                   bytes_info->total, rate, eta);
    } else {
        if (show_eta) eta = elapsed * (1.0 - fraction) / fraction;
        indic__build_details(details, sizeof details, show_elapsed, show_eta,
                             elapsed, eta);
    }

    label_cols = indic__label_cols(name);
    if (ansi_on) {
        int max_cols = term_width > 1 ? term_width - 1 : 1;
        int bar_chrome = indeterminate ? 2 : 7;
        int min_usable_bar = 4;
        int avail, label_budget;
        size_t used_label_cols;

        details_bytes = strlen(details);
        if (show_eta && bar_chrome + (int)details_bytes + min_usable_bar > max_cols) {
            show_eta = 0;
            if (bytes_info) {
                indic__build_bytes_details(details, sizeof details, show_bytes,
                                           show_rate, 0, bytes_info->done,
                                           bytes_info->total, rate, eta);
            } else {
                indic__build_details(details, sizeof details, show_elapsed, 0,
                                     elapsed, eta);
            }
            details_bytes = strlen(details);
        }
        if (bytes_info) {
            if (show_rate && bar_chrome + (int)details_bytes + min_usable_bar > max_cols) {
                show_rate = 0;
                indic__build_bytes_details(details, sizeof details, show_bytes,
                                           0, 0, bytes_info->done,
                                           bytes_info->total, rate, eta);
                details_bytes = strlen(details);
            }
            if (show_bytes && bar_chrome + (int)details_bytes + min_usable_bar > max_cols) {
                show_bytes = 0;
                details[0] = '\0';
                details_bytes = 0;
            }
        } else if (show_elapsed &&
                   bar_chrome + (int)details_bytes + min_usable_bar > max_cols) {
            show_elapsed = 0;
            indic__build_details(details, sizeof details, 0, 0, elapsed, eta);
            details_bytes = strlen(details);
        }

        avail = max_cols - bar_chrome - (int)details_bytes;
        if (avail < 1) avail = 1;

        if (req_width > 0) {
            bar_width = req_width > avail ? avail : req_width;
            label_budget = avail - bar_width;
        } else {
            int min_bar = avail < 10 ? avail : 10;
            label_budget = avail - min_bar;
        }
        used_label_cols = indic__fit_label(name, label_cols, label_budget,
                                           &label_prefix_bytes, &label_bytes,
                                           &label_ellipsis, &sep_bytes);
        if (req_width <= 0) {
            int max_bar = avail < 50 ? avail : 50;
            bar_width = avail - (int)used_label_cols;
            if (bar_width > max_bar) bar_width = max_bar;
            if (bar_width < 1) bar_width = 1;
        }
    } else {
        details_bytes = strlen(details);
        label_prefix_bytes = strlen(name);
        label_bytes = label_prefix_bytes;
        sep_bytes = label_bytes > 0 ? 1 : 0;
        if (req_width > 0) {
            bar_width = req_width;
        } else {
            bar_width = term_width - 10;
            if (bar_width > 50) bar_width = 50;
            if (bar_width < 10) bar_width = 10;
        }
    }

    bar_size = indic__progress_str_size(bar_width, flags);
    if (!bar_size || bar_size > (size_t)-1 - details_bytes ||
        label_bytes + sep_bytes > (size_t)-1 - bar_size - details_bytes) {
        return NULL;
    }
    line_size = label_bytes + sep_bytes + bar_size + details_bytes;
    if (line_size > stack_size) {
        line = (char *)malloc(line_size);
        if (!line) return NULL;
    }

    p = line;
    if (label_bytes) {
        indic__copy_sanitized(p, name, label_prefix_bytes);
        p += label_prefix_bytes;
        if (label_ellipsis) {
            memcpy(p, "...", 3);
            p += 3;
        }
        *p++ = ' ';
    }
    if (indeterminate) {
        *p++ = '[';
        for (i = 0; i < bar_width; i++) {
            const char *glyph = indic__progress_glyph(
                flags, i == bar->tick % bar_width);
            size_t glyph_size = strlen(glyph);
            memcpy(p, glyph, glyph_size);
            p += glyph_size;
        }
        *p++ = ']';
        bar->tick++;
    } else {
        *p++ = '[';
        p = indic__render_bar_cells(p, fraction, bar_width, flags);
        snprintf(p, line_size - (size_t)(p - line), "] %3d%%",
                 (int)(fraction * 100.0 + 0.5));
        p += strlen(p);
    }
    memcpy(p, details, details_bytes + 1);
    p += details_bytes;

    complete = !indeterminate && fraction >= 1.0;
    if (complete) indic__bar_reset(bar);
    if (out_complete) *out_complete = complete;
    if (out_len) *out_len = (size_t)(p - line);
    return line;
}

static void indic__context_progress_emit(
    indic_context *context, const char *label, double fraction,
    const indic_progress_options *options,
    const struct indic__progress_bytes_info *bytes_info) {
    char line_stack[INDIC__STACK_LINE];
    char *line;
    size_t line_len = 0;
    int complete = 0;

    if (!context) return;
    indic__lock(&context->lock);
    line = indic__format_progress_line(
        &context->progress, context->ansi_on, context->flags,
        indic__context_term_width_locked(context), label, fraction, options,
        bytes_info, line_stack, sizeof line_stack, &complete, &line_len);
    if (!line) {
        indic__unlock(&context->lock);
        return;
    }
    if (context->ansi_on && !complete)
        indic__context_set_active_line(context, line, line_len);
    else
        context->active_line_len = 0;

    indic__lock(&indic__output_lock);
    if (context->ansi_on) {
        fprintf(indic__output_stream(context), "\r\033[K%s", line);
        if (complete) fputc('\n', indic__output_stream(context));
        fflush(indic__output_stream(context));
    } else if (complete) {
        fprintf(indic__output_stream(context), "%s\n", line);
        fflush(indic__output_stream(context));
    }
    indic__unlock(&indic__output_lock);
    if (line != line_stack) free(line);
    indic__unlock(&context->lock);
}

void indic_context_progress_update_ex(indic_context *context, const char *label,
                                      double fraction,
                                      const indic_progress_options *options) {
    indic__context_progress_emit(context, label, fraction, options, NULL);
}

void indic_context_progress_bytes(indic_context *context, const char *label,
                                  unsigned long long done_bytes,
                                  unsigned long long total_bytes) {
    indic_context_progress_bytes_ex(context, label, done_bytes, total_bytes,
                                    NULL);
}

void indic_context_progress_bytes_ex(indic_context *context,
                                     const char *label,
                                     unsigned long long done_bytes,
                                     unsigned long long total_bytes,
                                     const indic_progress_options *options) {
    struct indic__progress_bytes_info info;
    info.done = done_bytes;
    info.total = total_bytes;
    indic__context_progress_emit(context, label, 0.0, options, &info);
}

void indic_progress_update(const char *label, double fraction) {
    indic_context_progress_update(&indic__default_context, label, fraction);
}

void indic_progress_update_ex(const char *label, double fraction,
                              const indic_progress_options *options) {
    indic_context_progress_update_ex(&indic__default_context, label, fraction,
                                     options);
}

void indic_progress_bytes(const char *label,
                          unsigned long long done_bytes,
                          unsigned long long total_bytes) {
    indic_context_progress_bytes(&indic__default_context, label, done_bytes,
                                 total_bytes);
}

void indic_progress_bytes_ex(const char *label,
                             unsigned long long done_bytes,
                             unsigned long long total_bytes,
                             const indic_progress_options *options) {
    indic_context_progress_bytes_ex(&indic__default_context, label, done_bytes,
                                    total_bytes, options);
}

static char *indic__strdup(const char *s) {
    size_t len = strlen(s);
    char *copy = (char *)malloc(len + 1);
    if (copy) memcpy(copy, s, len + 1);
    return copy;
}

static void indic__spinner_free_custom(struct indic__spinner_state *sp) {
    size_t i;
    if (!sp || !sp->custom_frames) return;
    for (i = 0; i < sp->custom_count; i++)
        free(sp->custom_frames[i]);
    free(sp->custom_frames);
    sp->custom_frames = NULL;
    sp->custom_count = 0;
}

static void indic__spinner_reset(struct indic__spinner_state *sp) {
    if (!sp) return;
    sp->tick = 0;
    sp->active = 0;
    sp->last_at = 0.0;
}

static int indic__spinner_preset(indic_spinner_style style, unsigned flags,
                                 const char *const **out_frames,
                                 size_t *out_count) {
    static const char *const line_frames[4] = { "|", "/", "-", "\\" };
    static const char *const braille_frames[10] = {
        "\xE2\xA0\x8B", "\xE2\xA0\x99", "\xE2\xA0\xB9", "\xE2\xA0\xB8",
        "\xE2\xA0\xBC", "\xE2\xA0\xB4", "\xE2\xA0\xA6", "\xE2\xA0\xA7",
        "\xE2\xA0\x87", "\xE2\xA0\x8F"
    };
    static const char *const dots_frames[4] = { ".  ", ".. ", "...", "   " };
    static const char *const pulse_frames[6] = {
        "\xE2\x96\x88", "\xE2\x96\x93", "\xE2\x96\x92",
        "\xE2\x96\x91", "\xE2\x96\x92", "\xE2\x96\x93"
    };
    static const char *const pulse_ascii_frames[6] = {
        "#", "=", "-", " ", "-", "="
    };
    static const char *const bouncing_frames[6] = {
        "[=   ]", "[ =  ]", "[  = ]", "[   =]", "[  = ]", "[ =  ]"
    };
    int ascii = (flags & INDIC_FLAG_ASCII) != 0;

    switch (style) {
    case INDIC_SPINNER_BRAILLE:
        if (ascii) {
            *out_frames = line_frames;
            *out_count = 4;
        } else {
            *out_frames = braille_frames;
            *out_count = 10;
        }
        return 0;
    case INDIC_SPINNER_DOTS:
        *out_frames = dots_frames;
        *out_count = 4;
        return 0;
    case INDIC_SPINNER_PULSE:
        if (ascii) {
            *out_frames = pulse_ascii_frames;
            *out_count = 6;
        } else {
            *out_frames = pulse_frames;
            *out_count = 6;
        }
        return 0;
    case INDIC_SPINNER_BOUNCING:
        *out_frames = bouncing_frames;
        *out_count = 6;
        return 0;
    case INDIC_SPINNER_LINE:
    default:
        *out_frames = line_frames;
        *out_count = 4;
        return 0;
    }
}

static const char *indic__spinner_frame_at(const char *const *frames,
                                          size_t count, int tick) {
    int n = (int)count;
    int idx = ((tick % n) + n) % n;
    return frames[idx];
}

static const char *indic__spinner_next_frame(struct indic__spinner_state *sp,
                                            unsigned flags) {
    const char *const *frames = NULL;
    size_t count = 0;
    const char *frame;

    if (sp->style == INDIC_SPINNER_CUSTOM && sp->custom_frames &&
        sp->custom_count > 0) {
        frame = indic__spinner_frame_at(
            (const char *const *)sp->custom_frames, sp->custom_count, sp->tick);
    } else {
        indic__spinner_preset(sp->style, flags, &frames, &count);
        frame = indic__spinner_frame_at(frames, count, sp->tick);
    }
    sp->tick++;
    return frame;
}

static int indic__spinner_set_style(struct indic__spinner_state *sp,
                                    indic_spinner_style style) {
    if (!sp) return -1;
    if (style == INDIC_SPINNER_CUSTOM) {
        if (!sp->custom_frames || sp->custom_count == 0) return -1;
    } else if (style < INDIC_SPINNER_LINE || style > INDIC_SPINNER_CUSTOM) {
        return -1;
    }
    sp->style = style;
    sp->tick = 0;
    return 0;
}

static int indic__spinner_set_frames(struct indic__spinner_state *sp,
                                     const char *const *frames, size_t count) {
    char **copies;
    size_t i;

    if (!sp || !frames || count == 0) return -1;
    for (i = 0; i < count; i++) {
        if (!frames[i]) return -1;
    }
    copies = (char **)calloc(count, sizeof *copies);
    if (!copies) return -1;
    for (i = 0; i < count; i++) {
        copies[i] = indic__strdup(frames[i]);
        if (!copies[i]) {
            while (i > 0) free(copies[--i]);
            free(copies);
            return -1;
        }
    }
    indic__spinner_free_custom(sp);
    sp->custom_frames = copies;
    sp->custom_count = count;
    sp->style = INDIC_SPINNER_CUSTOM;
    sp->tick = 0;
    return 0;
}

static void indic__spinner_set_fps(struct indic__spinner_state *sp, int fps) {
    if (!sp) return;
    if (fps <= 0)
        sp->interval = -1.0;
    else
        sp->interval = 1.0 / (double)fps;
}

static int indic__spinner_should_draw(struct indic__spinner_state *sp,
                                      double default_interval) {
    double interval = sp->interval != 0.0 ? sp->interval : default_interval;
    double now;

    if (interval <= 0.0) {
        sp->active = 1;
        return 1;
    }
    now = indic__now();
    if (sp->active && (now - sp->last_at) < interval)
        return 0;
    sp->last_at = now;
    sp->active = 1;
    return 1;
}

char indic_spinner_frame(int tick) {
    static const char frames[4] = { '|', '/', '-', '\\' };
    return frames[((tick % 4) + 4) % 4];
}

const char *indic_spinner_frame_str(indic_spinner_style style, int tick) {
    const char *const *frames = NULL;
    size_t count = 0;
    if (style == INDIC_SPINNER_CUSTOM) style = INDIC_SPINNER_LINE;
    indic__spinner_preset(style, INDIC_FLAG_NONE, &frames, &count);
    return indic__spinner_frame_at(frames, count, tick);
}

int indic_context_spinner_set_style(indic_context *context,
                                    indic_spinner_style style) {
    int result;
    if (!context) return -1;
    indic__lock(&context->lock);
    result = indic__spinner_set_style(&context->spinner, style);
    indic__unlock(&context->lock);
    return result;
}

int indic_context_spinner_set_frames(indic_context *context,
                                     const char *const *frames, size_t count) {
    int result;
    if (!context) return -1;
    indic__lock(&context->lock);
    result = indic__spinner_set_frames(&context->spinner, frames, count);
    indic__unlock(&context->lock);
    return result;
}

void indic_context_spinner_set_fps(indic_context *context, int fps) {
    if (!context) return;
    indic__lock(&context->lock);
    indic__spinner_set_fps(&context->spinner, fps);
    indic__unlock(&context->lock);
}

void indic_context_spinner_tick(indic_context *context, const char *msg) {
    const char *frame;
    const char *text = msg ? msg : "";
    if (!context) return;
    indic__lock(&context->lock);
    if (context->ansi_on &&
        indic__spinner_should_draw(&context->spinner,
                                   INDIC__SPINNER_DEFAULT_INTERVAL)) {
        size_t flen, tlen, needed;
        char stack_buf[INDIC__STACK_LINE];
        char *buf = stack_buf;

        frame = indic__spinner_next_frame(&context->spinner, context->flags);
        flen = strlen(frame);
        tlen = strlen(text);
        needed = flen + 1 + tlen + 1;
        if (needed > sizeof stack_buf)
            buf = (char *)malloc(needed);
        if (buf) {
            memcpy(buf, frame, flen);
            buf[flen] = ' ';
            memcpy(buf + flen + 1, text, tlen + 1);
            indic__context_set_active_line(context, buf, flen + 1 + tlen);
            if (buf != stack_buf) free(buf);
        }

        indic__lock(&indic__output_lock);
        fprintf(indic__output_stream(context), "\r\033[K%s %s", frame, text);
        fflush(indic__output_stream(context));
        indic__unlock(&indic__output_lock);
    }
    indic__unlock(&context->lock);
}

static void indic__context_spinner_finish(indic_context *context,
                                          const char *symbol, const char *color,
                                          const char *plain_prefix,
                                          const char *msg) {
    const char *text = msg ? msg : "";
    if (!context) return;
    indic__lock(&context->lock);
    indic__spinner_reset(&context->spinner);
    context->active_line_len = 0;
    indic__lock(&indic__output_lock);
    if (context->ansi_on)
        fprintf(indic__output_stream(context), "\r\033[K%s%s%s %s\n",
                context->color_on ? color : "",
                symbol,
                context->color_on ? INDIC_RESET : "", text);
    else
        fprintf(indic__output_stream(context), "%s: %s\n", plain_prefix, text);
    fflush(indic__output_stream(context));
    indic__unlock(&indic__output_lock);
    indic__unlock(&context->lock);
}

void indic_context_spinner_done(indic_context *context, const char *msg) {
    indic__context_spinner_finish(context, "\xE2\x9C\x94", INDIC_GREEN,
                                  "done", msg);
}

void indic_context_spinner_fail(indic_context *context, const char *msg) {
    indic__context_spinner_finish(context, "\xE2\x9C\x98", INDIC_RED,
                                  "fail", msg);
}

void indic_context_spinner_warn(indic_context *context, const char *msg) {
    indic__context_spinner_finish(context, "!", INDIC_YELLOW,
                                  "warn", msg);
}

int indic_spinner_set_style(indic_spinner_style style) {
    return indic_context_spinner_set_style(&indic__default_context, style);
}

int indic_spinner_set_frames(const char *const *frames, size_t count) {
    return indic_context_spinner_set_frames(&indic__default_context, frames,
                                            count);
}

void indic_spinner_set_fps(int fps) {
    indic_context_spinner_set_fps(&indic__default_context, fps);
}

void indic_spinner_tick(const char *msg) {
    indic_context_spinner_tick(&indic__default_context, msg);
}

void indic_spinner_done(const char *msg) {
    indic_context_spinner_done(&indic__default_context, msg);
}

void indic_spinner_fail(const char *msg) {
    indic_context_spinner_fail(&indic__default_context, msg);
}

void indic_spinner_warn(const char *msg) {
    indic_context_spinner_warn(&indic__default_context, msg);
}

struct indic__multi_slot {
    int active;
    struct indic__bar_state bar;
    struct indic__spinner_state spinner;
    char *line;
    size_t line_cap;
};

struct indic_multi {
    indic_context *context;
    struct indic__multi_slot *slots;
    size_t count;
    size_t capacity;
    int rendered_lines;
    volatile int lock;
};

static int indic__multi_set_slot_line(struct indic__multi_slot *slot,
                                      const char *text, size_t len) {
    size_t needed = len + 1;
    if (needed > slot->line_cap) {
        size_t new_cap = slot->line_cap ? slot->line_cap : 64;
        char *grown;
        while (new_cap < needed) {
            if (new_cap > (size_t)-1 / 2) {
                new_cap = needed;
                break;
            }
            new_cap *= 2;
        }
        grown = (char *)realloc(slot->line, new_cap);
        if (!grown) return -1;
        slot->line = grown;
        slot->line_cap = new_cap;
    }
    if (len) memcpy(slot->line, text, len);
    slot->line[len] = '\0';
    return 0;
}

static size_t indic__multi_format_sanitized(char *dst, size_t dst_size,
                                            const char *src, int ansi_on,
                                            int max_cols) {
    const char *text = src ? src : "";
    size_t raw_len = strlen(text);
    size_t copy_bytes;

    if (!dst || dst_size == 0) return 0;
    if (ansi_on && max_cols >= 0) {
        copy_bytes = indic__utf8_prefix_bytes(text, (size_t)max_cols);
    } else {
        copy_bytes = raw_len;
    }
    if (copy_bytes >= dst_size) copy_bytes = dst_size - 1;
    if (copy_bytes) indic__copy_sanitized(dst, text, copy_bytes);
    dst[copy_bytes] = '\0';
    return copy_bytes;
}

static void indic__multi_context_info(indic_context *context, int *ansi_on,
                                      int *color_on, unsigned *flags,
                                      int *term_width, int *term_rows) {
    indic__lock(&context->lock);
    if (ansi_on) *ansi_on = context->ansi_on;
    if (color_on) *color_on = context->color_on != 0;
    if (flags) *flags = context->flags;
    if (term_width) *term_width = indic__context_term_width_locked(context);
    if (term_rows) *term_rows = indic__context_term_rows_locked(context);
    indic__unlock(&context->lock);
}

static void indic__multi_render_locked(indic_multi *multi,
                                       const char *prefix_line,
                                       int term_rows) {
    char header[64];
    size_t header_len = 0;
    size_t prefix_len = prefix_line ? strlen(prefix_line) : 0;
    size_t total_len = 0;
    size_t i;
    int new_rendered = 0;
    char stack_buf[INDIC__STACK_LINE * 4];
    char *buf = stack_buf, *p;
    FILE *out;

    if (multi->rendered_lines > 0) {
        int up = multi->rendered_lines;
        if (term_rows > 1 && up >= term_rows) up = term_rows - 1;
        snprintf(header, sizeof header, "\033[%dA\r\033[J", up);
        header_len = strlen(header);
    }

    total_len = header_len;
    if (prefix_line) total_len += prefix_len + 1;
    for (i = 0; i < multi->count; i++) {
        if (!multi->slots[i].active) continue;
        if (multi->slots[i].line) total_len += strlen(multi->slots[i].line);
        total_len += 1;
        new_rendered++;
    }

    if (total_len == 0) {
        multi->rendered_lines = 0;
        return;
    }

    if (total_len > sizeof stack_buf) {
        buf = (char *)malloc(total_len);
        if (!buf) return;
    }

    p = buf;
    if (header_len) {
        memcpy(p, header, header_len);
        p += header_len;
    }
    if (prefix_line) {
        if (prefix_len) {
            memcpy(p, prefix_line, prefix_len);
            p += prefix_len;
        }
        *p++ = '\n';
    }
    for (i = 0; i < multi->count; i++) {
        if (!multi->slots[i].active) continue;
        if (multi->slots[i].line) {
            size_t len = strlen(multi->slots[i].line);
            if (len) {
                memcpy(p, multi->slots[i].line, len);
                p += len;
            }
        }
        *p++ = '\n';
    }

    out = indic__output_stream(multi->context);
    indic__lock(&indic__output_lock);
    fwrite(buf, 1, (size_t)(p - buf), out);
    fflush(out);
    indic__unlock(&indic__output_lock);

    if (buf != stack_buf) free(buf);
    multi->rendered_lines = new_rendered;
}

indic_multi *indic_multi_create(indic_context *context) {
    indic_multi *multi = (indic_multi *)calloc(1, sizeof *multi);
    if (!multi) return NULL;
    multi->context = context ? context : &indic__default_context;
    return multi;
}

void indic_multi_finish(indic_multi *multi) {
    size_t i;
    if (!multi) return;
    indic__lock(&multi->lock);
    for (i = 0; i < multi->count; i++) {
        multi->slots[i].active = 0;
        indic__bar_reset(&multi->slots[i].bar);
    }
    multi->rendered_lines = 0;
    indic__unlock(&multi->lock);
}

void indic_multi_destroy(indic_multi *multi) {
    size_t i;
    if (!multi) return;
    indic_multi_finish(multi);
    for (i = 0; i < multi->count; i++) {
        free(multi->slots[i].line);
        indic__spinner_free_custom(&multi->slots[i].spinner);
    }
    free(multi->slots);
    free(multi);
}

indic_multi_slot indic_multi_add(indic_multi *multi, const char *initial_line) {
    int ansi_on = 0, term_width = 80, term_rows = 24;
    int max_cols;
    char stack_line[INDIC__STACK_LINE];
    char *line = stack_line;
    size_t raw_len, line_len;
    indic_multi_slot slot_id;
    struct indic__multi_slot *slot;

    if (!multi) return INDIC_MULTI_INVALID_SLOT;
    indic__multi_context_info(multi->context, &ansi_on, NULL, NULL,
                              &term_width, &term_rows);
    max_cols = term_width > 1 ? term_width - 1 : 1;
    raw_len = initial_line ? strlen(initial_line) : 0;
    if (raw_len + 1 > sizeof stack_line) {
        line = (char *)malloc(raw_len + 1);
        if (!line) return INDIC_MULTI_INVALID_SLOT;
    }
    line_len = indic__multi_format_sanitized(
        line, raw_len + 1, initial_line, ansi_on, max_cols);

    indic__lock(&multi->lock);
    if (multi->count == multi->capacity) {
        size_t new_cap = multi->capacity ? multi->capacity * 2 : 8;
        struct indic__multi_slot *grown = (struct indic__multi_slot *)realloc(
            multi->slots, new_cap * sizeof *grown);
        if (!grown) {
            indic__unlock(&multi->lock);
            if (line != stack_line) free(line);
            return INDIC_MULTI_INVALID_SLOT;
        }
        memset(grown + multi->capacity, 0,
               (new_cap - multi->capacity) * sizeof *grown);
        multi->slots = grown;
        multi->capacity = new_cap;
    }
    slot_id = (indic_multi_slot)multi->count;
    slot = &multi->slots[multi->count];
    if (indic__multi_set_slot_line(slot, line, line_len) != 0) {
        indic__unlock(&multi->lock);
        if (line != stack_line) free(line);
        return INDIC_MULTI_INVALID_SLOT;
    }
    slot->active = 1;
    indic__bar_reset(&slot->bar);
    indic__spinner_reset(&slot->spinner);
    multi->count++;

    if (ansi_on) indic__multi_render_locked(multi, NULL, term_rows);
    indic__unlock(&multi->lock);

    if (line != stack_line) free(line);
    return slot_id;
}

int indic_multi_remove(indic_multi *multi, indic_multi_slot slot_id) {
    int ansi_on = 0, term_rows = 24;
    struct indic__multi_slot *slot;

    if (!multi || slot_id < 0) return -1;
    indic__multi_context_info(multi->context, &ansi_on, NULL, NULL,
                              NULL, &term_rows);
    indic__lock(&multi->lock);
    if ((size_t)slot_id >= multi->count || !multi->slots[slot_id].active) {
        indic__unlock(&multi->lock);
        return -1;
    }
    slot = &multi->slots[slot_id];
    slot->active = 0;
    indic__bar_reset(&slot->bar);
    if (ansi_on) indic__multi_render_locked(multi, NULL, term_rows);
    indic__unlock(&multi->lock);
    return 0;
}

void indic_multi_progress_update(indic_multi *multi, indic_multi_slot slot_id,
                                 const char *label, double fraction) {
    indic_multi_progress_update_ex(multi, slot_id, label, fraction, NULL);
}

static void indic__multi_progress_emit(
    indic_multi *multi, indic_multi_slot slot_id, const char *label,
    double fraction, const indic_progress_options *options,
    const struct indic__progress_bytes_info *bytes_info) {
    int ansi_on = 0, term_width = 80, term_rows = 24;
    unsigned flags = INDIC_FLAG_NONE;
    char line_stack[INDIC__STACK_LINE];
    char *line;
    size_t line_len = 0;
    int complete = 0;
    struct indic__multi_slot *slot;

    if (!multi || slot_id < 0) return;
    indic__multi_context_info(multi->context, &ansi_on, NULL, &flags,
                              &term_width, &term_rows);

    indic__lock(&multi->lock);
    if ((size_t)slot_id >= multi->count || !multi->slots[slot_id].active) {
        indic__unlock(&multi->lock);
        return;
    }
    slot = &multi->slots[slot_id];
    line = indic__format_progress_line(
        &slot->bar, ansi_on, flags, term_width, label, fraction, options,
        bytes_info, line_stack, sizeof line_stack, &complete, &line_len);
    if (!line) {
        indic__unlock(&multi->lock);
        return;
    }

    if (complete) {
        slot->active = 0;
        if (ansi_on) {
            indic__multi_render_locked(multi, line, term_rows);
        } else {
            FILE *out = indic__output_stream(multi->context);
            indic__lock(&indic__output_lock);
            fprintf(out, "%s\n", line);
            fflush(out);
            indic__unlock(&indic__output_lock);
        }
    } else {
        if (indic__multi_set_slot_line(slot, line, line_len) == 0 && ansi_on)
            indic__multi_render_locked(multi, NULL, term_rows);
    }
    indic__unlock(&multi->lock);
    if (line != line_stack) free(line);
}

void indic_multi_progress_update_ex(indic_multi *multi, indic_multi_slot slot_id,
                                    const char *label, double fraction,
                                    const indic_progress_options *options) {
    indic__multi_progress_emit(multi, slot_id, label, fraction, options, NULL);
}

void indic_multi_progress_bytes(indic_multi *multi, indic_multi_slot slot_id,
                                const char *label,
                                unsigned long long done_bytes,
                                unsigned long long total_bytes) {
    indic_multi_progress_bytes_ex(multi, slot_id, label, done_bytes, total_bytes,
                                  NULL);
}

void indic_multi_progress_bytes_ex(indic_multi *multi,
                                   indic_multi_slot slot_id,
                                   const char *label,
                                   unsigned long long done_bytes,
                                   unsigned long long total_bytes,
                                   const indic_progress_options *options) {
    struct indic__progress_bytes_info info;
    info.done = done_bytes;
    info.total = total_bytes;
    indic__multi_progress_emit(multi, slot_id, label, 0.0, options, &info);
}

void indic_multi_progress_reset(indic_multi *multi, indic_multi_slot slot_id) {
    if (!multi || slot_id < 0) return;
    indic__lock(&multi->lock);
    if ((size_t)slot_id < multi->count && multi->slots[slot_id].active)
        indic__bar_reset(&multi->slots[slot_id].bar);
    indic__unlock(&multi->lock);
}

int indic_multi_spinner_set_style(indic_multi *multi, indic_multi_slot slot_id,
                                  indic_spinner_style style) {
    int result = -1;
    if (!multi || slot_id < 0) return -1;
    indic__lock(&multi->lock);
    if ((size_t)slot_id < multi->count && multi->slots[slot_id].active)
        result = indic__spinner_set_style(&multi->slots[slot_id].spinner, style);
    indic__unlock(&multi->lock);
    return result;
}

int indic_multi_spinner_set_frames(indic_multi *multi, indic_multi_slot slot_id,
                                   const char *const *frames, size_t count) {
    int result = -1;
    if (!multi || slot_id < 0) return -1;
    indic__lock(&multi->lock);
    if ((size_t)slot_id < multi->count && multi->slots[slot_id].active)
        result = indic__spinner_set_frames(&multi->slots[slot_id].spinner,
                                            frames, count);
    indic__unlock(&multi->lock);
    return result;
}

void indic_multi_spinner_tick(indic_multi *multi, indic_multi_slot slot_id,
                              const char *msg) {
    int ansi_on = 0, term_width = 80, term_rows = 24;
    unsigned flags = 0;
    double interval;
    int max_cols;
    char line_stack[INDIC__STACK_LINE];
    char *line = line_stack;
    const char *frame;
    size_t msg_len, frame_len, frame_cols, buf_size, written;
    struct indic__multi_slot *slot;

    if (!multi || slot_id < 0) return;
    indic__lock(&multi->context->lock);
    ansi_on = multi->context->ansi_on;
    flags = multi->context->flags;
    interval = multi->context->spinner.interval;
    term_width = indic__context_term_width_locked(multi->context);
    term_rows = indic__context_term_rows_locked(multi->context);
    indic__unlock(&multi->context->lock);
    if (!ansi_on) return;

    max_cols = term_width > 1 ? term_width - 1 : 1;
    msg_len = msg ? strlen(msg) : 0;

    indic__lock(&multi->lock);
    if ((size_t)slot_id >= multi->count || !multi->slots[slot_id].active) {
        indic__unlock(&multi->lock);
        return;
    }
    slot = &multi->slots[slot_id];
    if (!indic__spinner_should_draw(&slot->spinner,
                                    interval != 0.0
                                        ? interval
                                        : INDIC__SPINNER_DEFAULT_INTERVAL)) {
        indic__unlock(&multi->lock);
        return;
    }
    frame = indic__spinner_next_frame(&slot->spinner, flags);
    frame_len = strlen(frame);
    frame_cols = indic__label_cols(frame);
    buf_size = frame_len + 1 + msg_len + 1;
    if (buf_size > sizeof line_stack) {
        line = (char *)malloc(buf_size);
        if (!line) {
            indic__unlock(&multi->lock);
            return;
        }
    }
    memcpy(line, frame, frame_len);
    line[frame_len] = ' ';
    written = indic__multi_format_sanitized(
        line + frame_len + 1, buf_size - frame_len - 1, msg, 1,
        max_cols > (int)(frame_cols + 1) ? max_cols - (int)(frame_cols + 1) : 0);
    if (indic__multi_set_slot_line(slot, line, frame_len + 1 + written) == 0)
        indic__multi_render_locked(multi, NULL, term_rows);
    indic__unlock(&multi->lock);
    if (line != line_stack) free(line);
}

static void indic__multi_spinner_finish(indic_multi *multi,
                                        indic_multi_slot slot_id,
                                        const char *symbol, const char *color,
                                        const char *plain_prefix,
                                        const char *msg) {
    int ansi_on = 0, color_on = 0, term_width = 80, term_rows = 24;
    int max_cols;
    char line_stack[INDIC__STACK_LINE];
    char *line = line_stack;
    size_t msg_len, prefix_len, buf_size;
    struct indic__multi_slot *slot;

    if (!multi || slot_id < 0) return;
    indic__multi_context_info(multi->context, &ansi_on, &color_on, NULL,
                              &term_width, &term_rows);

    max_cols = term_width > 1 ? term_width - 1 : 1;
    msg_len = msg ? strlen(msg) : 0;
    prefix_len = ansi_on
                     ? (strlen(symbol) + 1 +
                        (color_on ? strlen(color) + strlen(INDIC_RESET) : 0))
                     : (strlen(plain_prefix) + 2);
    buf_size = prefix_len + msg_len + 1;
    if (buf_size > sizeof line_stack) {
        line = (char *)malloc(buf_size);
        if (!line) return;
    }

    if (ansi_on) {
        const char *c_start = color_on ? color : "";
        const char *c_end = color_on ? INDIC_RESET : "";
        int head = snprintf(line, buf_size, "%s%s%s ", c_start, symbol, c_end);
        if (head > 0 && (size_t)head < buf_size) {
            indic__multi_format_sanitized(
                line + head, buf_size - (size_t)head, msg, 1,
                max_cols > 2 ? max_cols - 2 : 0);
        }
    } else {
        int head = snprintf(line, buf_size, "%s: ", plain_prefix);
        if (head > 0 && (size_t)head < buf_size) {
            indic__multi_format_sanitized(
                line + head, buf_size - (size_t)head, msg, 0, -1);
        }
    }

    indic__lock(&multi->lock);
    if ((size_t)slot_id >= multi->count || !multi->slots[slot_id].active) {
        indic__unlock(&multi->lock);
        if (line != line_stack) free(line);
        return;
    }
    slot = &multi->slots[slot_id];
    slot->active = 0;
    indic__bar_reset(&slot->bar);
    indic__spinner_reset(&slot->spinner);

    if (ansi_on) {
        indic__multi_render_locked(multi, line, term_rows);
    } else {
        FILE *out = indic__output_stream(multi->context);
        indic__lock(&indic__output_lock);
        fprintf(out, "%s\n", line);
        fflush(out);
        indic__unlock(&indic__output_lock);
    }
    indic__unlock(&multi->lock);
    if (line != line_stack) free(line);
}

void indic_multi_spinner_done(indic_multi *multi, indic_multi_slot slot_id,
                              const char *msg) {
    indic__multi_spinner_finish(multi, slot_id, "\xE2\x9C\x94", INDIC_GREEN,
                                "done", msg);
}

void indic_multi_spinner_fail(indic_multi *multi, indic_multi_slot slot_id,
                              const char *msg) {
    indic__multi_spinner_finish(multi, slot_id, "\xE2\x9C\x98", INDIC_RED,
                                "fail", msg);
}

void indic_multi_spinner_warn(indic_multi *multi, indic_multi_slot slot_id,
                              const char *msg) {
    indic__multi_spinner_finish(multi, slot_id, "!", INDIC_YELLOW,
                                "warn", msg);
}

void indic_multi_println(indic_multi *multi, const char *msg) {
    int ansi_on = 0, term_rows = 24;
    const char *text = msg ? msg : "";

    if (!multi) return;
    indic__multi_context_info(multi->context, &ansi_on, NULL, NULL,
                              NULL, &term_rows);
    indic__lock(&multi->lock);
    if (ansi_on) {
        indic__multi_render_locked(multi, text, term_rows);
    } else {
        FILE *out = indic__output_stream(multi->context);
        indic__lock(&indic__output_lock);
        fprintf(out, "%s\n", text);
        fflush(out);
        indic__unlock(&indic__output_lock);
    }
    indic__unlock(&multi->lock);
}

/* Status logging helpers */
static void indic__context_vlog(indic_context *context, const char *symbol,
                                const char *ascii_symbol, const char *color,
                                const char *plain_tag, const char *fmt,
                                va_list ap) {
    FILE *out;
    const char *sym;
    if (!context || !fmt) return;
    indic__lock(&context->lock);
    out = indic__output_stream(context);
    sym = (context->flags & INDIC_FLAG_ASCII) ? ascii_symbol : symbol;
    indic__lock(&indic__output_lock);
    if (context->ansi_on) {
        if (context->active_line_len > 0) fputs("\r\033[K", out);
        if (context->color_on && color && color[0]) fputs(color, out);
        fputs(sym, out);
        if (context->color_on && color && color[0]) fputs(INDIC_RESET, out);
        fputc(' ', out);
        vfprintf(out, fmt, ap);
        fputc('\n', out);
        if (context->active_line_len > 0 && context->active_line) {
            fputs(context->active_line, out);
        }
    } else {
        fprintf(out, "[%s] ", plain_tag);
        vfprintf(out, fmt, ap);
        fputc('\n', out);
    }
    fflush(out);
    indic__unlock(&indic__output_lock);
    indic__unlock(&context->lock);
}

void indic_context_log_info(indic_context *context, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    indic__context_vlog(context, "\xE2\x84\xB9", "i", INDIC_CYAN, "info",
                        fmt, ap);
    va_end(ap);
}

void indic_context_log_warn(indic_context *context, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    indic__context_vlog(context, "!", "!", INDIC_YELLOW, "warn", fmt, ap);
    va_end(ap);
}

void indic_context_log_error(indic_context *context, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    indic__context_vlog(context, "\xE2\x9C\x98", "x", INDIC_RED, "error",
                        fmt, ap);
    va_end(ap);
}

void indic_context_log_ok(indic_context *context, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    indic__context_vlog(context, "\xE2\x9C\x94", "+", INDIC_GREEN, "ok",
                        fmt, ap);
    va_end(ap);
}

void indic_log_info(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    indic__context_vlog(&indic__default_context, "\xE2\x84\xB9", "i",
                        INDIC_CYAN, "info", fmt, ap);
    va_end(ap);
}

void indic_log_warn(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    indic__context_vlog(&indic__default_context, "!", "!", INDIC_YELLOW,
                        "warn", fmt, ap);
    va_end(ap);
}

void indic_log_error(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    indic__context_vlog(&indic__default_context, "\xE2\x9C\x98", "x",
                        INDIC_RED, "error", fmt, ap);
    va_end(ap);
}

void indic_log_ok(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    indic__context_vlog(&indic__default_context, "\xE2\x9C\x94", "+",
                        INDIC_GREEN, "ok", fmt, ap);
    va_end(ap);
}

/* Layout primitives */
static void indic__repeat_glyph(FILE *out, const char *glyph, size_t count) {
    size_t i;
    for (i = 0; i < count; i++) fputs(glyph, out);
}

void indic_context_hr(indic_context *context, const char *title) {
    FILE *out;
    int term_width, width, color_on;
    const char *glyph;

    if (!context) return;
    indic__lock(&context->lock);
    out = indic__output_stream(context);
    term_width = indic__context_term_width_locked(context);
    width = term_width > 1 ? term_width - 1 : 1;
    color_on = context->color_on != 0;
    glyph = (context->flags & INDIC_FLAG_ASCII) ? "-" : "\xE2\x94\x80";

    indic__lock(&indic__output_lock);
    if (context->ansi_on && context->active_line_len > 0)
        fputs("\r\033[K", out);
    if (!title || !title[0]) {
        if (color_on) fputs(INDIC_DIM, out);
        indic__repeat_glyph(out, glyph, (size_t)width);
        if (color_on) fputs(INDIC_RESET, out);
    } else {
        size_t title_cols = indic__label_cols(title);
        size_t lead = width >= 6 ? 2 : 0;
        size_t avail_title = (size_t)width > lead + 2 ? (size_t)width - lead - 2 : 0;
        size_t used_cols = title_cols <= avail_title ? title_cols : avail_title;
        size_t title_bytes = indic__utf8_prefix_bytes(title, used_cols);
        size_t trail = (size_t)width > lead + used_cols + 2
                           ? (size_t)width - lead - used_cols - 2
                           : 0;

        if (lead > 0) {
            if (color_on) fputs(INDIC_DIM, out);
            indic__repeat_glyph(out, glyph, lead);
            if (color_on) fputs(INDIC_RESET, out);
            fputc(' ', out);
        }
        if (color_on) fputs(INDIC_BOLD, out);
        fwrite(title, 1, title_bytes, out);
        if (color_on) fputs(INDIC_RESET, out);
        if (trail > 0) {
            fputc(' ', out);
            if (color_on) fputs(INDIC_DIM, out);
            indic__repeat_glyph(out, glyph, trail);
            if (color_on) fputs(INDIC_RESET, out);
        }
    }
    fputc('\n', out);
    if (context->ansi_on && context->active_line_len > 0 &&
        context->active_line) {
        fputs(context->active_line, out);
    }
    fflush(out);
    indic__unlock(&indic__output_lock);
    indic__unlock(&context->lock);
}

void indic_hr(const char *title) {
    indic_context_hr(&indic__default_context, title);
}

static void indic__print_padded_cell(FILE *out, const char *text,
                                     size_t col_width) {
    const char *s = text ? text : "";
    size_t cols = indic__label_cols(s);
    size_t i;
    if (cols <= col_width) {
        fputs(s, out);
        for (i = cols; i < col_width; i++) fputc(' ', out);
    } else if (col_width >= 4) {
        size_t bytes = indic__utf8_prefix_bytes(s, col_width - 3);
        fwrite(s, 1, bytes, out);
        fputs("...", out);
    } else {
        size_t bytes = indic__utf8_prefix_bytes(s, col_width);
        fwrite(s, 1, bytes, out);
    }
}

void indic_context_kv(indic_context *context, const char *const *keys,
                      const char *const *values, size_t count) {
    FILE *out;
    size_t max_key = 0, i;
    int term_width, max_cols, color_on;

    if (!context || !keys || !values || count == 0) return;
    for (i = 0; i < count; i++) {
        size_t kc = keys[i] ? indic__label_cols(keys[i]) : 0;
        if (kc > max_key) max_key = kc;
    }

    indic__lock(&context->lock);
    out = indic__output_stream(context);
    term_width = indic__context_term_width_locked(context);
    max_cols = term_width > 1 ? term_width - 1 : 1;
    color_on = context->color_on != 0;
    if (max_key + 4 > (size_t)max_cols && max_cols > 6)
        max_key = (size_t)max_cols / 3;

    indic__lock(&indic__output_lock);
    if (context->ansi_on && context->active_line_len > 0)
        fputs("\r\033[K", out);
    for (i = 0; i < count; i++) {
        size_t val_budget = (size_t)max_cols > max_key + 3
                                ? (size_t)max_cols - max_key - 3
                                : 1;
        const char *val = values[i] ? values[i] : "";
        size_t val_cols = indic__label_cols(val);

        if (color_on) fputs(INDIC_DIM, out);
        indic__print_padded_cell(out, keys[i] ? keys[i] : "", max_key);
        fputs(" : ", out);
        if (color_on) fputs(INDIC_RESET, out);

        if (val_cols <= val_budget) {
            fputs(val, out);
        } else {
            indic__print_padded_cell(out, val, val_budget);
        }
        fputc('\n', out);
    }
    if (context->ansi_on && context->active_line_len > 0 &&
        context->active_line) {
        fputs(context->active_line, out);
    }
    fflush(out);
    indic__unlock(&indic__output_lock);
    indic__unlock(&context->lock);
}

void indic_kv(const char *const *keys, const char *const *values,
              size_t count) {
    indic_context_kv(&indic__default_context, keys, values, count);
}

void indic_context_table(indic_context *context, const char *const *headers,
                         const char *const *rows, size_t num_rows,
                         size_t num_cols) {
    FILE *out;
    size_t stack_widths[16];
    size_t *widths = stack_widths;
    size_t r, c, total_width = 0, sep_total;
    int term_width, max_cols, color_on, ascii;
    const char *vbar, *hbar, *cross;

    if (!context || num_cols == 0) return;
    if (num_cols > 16) {
        widths = (size_t *)calloc(num_cols, sizeof *widths);
        if (!widths) return;
    } else {
        memset(widths, 0, num_cols * sizeof *widths);
    }

    for (c = 0; c < num_cols; c++) {
        if (headers && headers[c]) {
            size_t w = indic__label_cols(headers[c]);
            if (w > widths[c]) widths[c] = w;
        }
        if (rows) {
            for (r = 0; r < num_rows; r++) {
                const char *cell = rows[r * num_cols + c];
                if (cell) {
                    size_t w = indic__label_cols(cell);
                    if (w > widths[c]) widths[c] = w;
                }
            }
        }
        if (widths[c] < 1) widths[c] = 1;
        total_width += widths[c];
    }

    indic__lock(&context->lock);
    out = indic__output_stream(context);
    term_width = indic__context_term_width_locked(context);
    max_cols = term_width > 1 ? term_width - 1 : 1;
    color_on = context->color_on != 0;
    ascii = (context->flags & INDIC_FLAG_ASCII) != 0;
    vbar = ascii ? " | " : " \xE2\x94\x82 ";
    hbar = ascii ? "-" : "\xE2\x94\x80";
    cross = ascii ? "-+-" : "\xE2\x94\x80\xE2\x94\xBC\xE2\x94\x80";

    sep_total = num_cols > 1 ? (num_cols - 1) * 3 : 0;
    while (total_width + sep_total > (size_t)max_cols) {
        size_t max_c = 0;
        for (c = 1; c < num_cols; c++) {
            if (widths[c] > widths[max_c]) max_c = c;
        }
        if (widths[max_c] <= 1) break;
        widths[max_c]--;
        total_width--;
    }

    indic__lock(&indic__output_lock);
    if (context->ansi_on && context->active_line_len > 0)
        fputs("\r\033[K", out);

    if (headers) {
        if (color_on) fputs(INDIC_BOLD, out);
        for (c = 0; c < num_cols; c++) {
            if (c > 0) fputs(vbar, out);
            indic__print_padded_cell(out, headers[c], widths[c]);
        }
        if (color_on) fputs(INDIC_RESET, out);
        fputc('\n', out);

        if (color_on) fputs(INDIC_DIM, out);
        for (c = 0; c < num_cols; c++) {
            if (c > 0) fputs(cross, out);
            indic__repeat_glyph(out, hbar, widths[c]);
        }
        if (color_on) fputs(INDIC_RESET, out);
        fputc('\n', out);
    }

    if (rows) {
        for (r = 0; r < num_rows; r++) {
            for (c = 0; c < num_cols; c++) {
                if (c > 0) fputs(vbar, out);
                indic__print_padded_cell(out, rows[r * num_cols + c], widths[c]);
            }
            fputc('\n', out);
        }
    }

    if (context->ansi_on && context->active_line_len > 0 &&
        context->active_line) {
        fputs(context->active_line, out);
    }
    fflush(out);
    indic__unlock(&indic__output_lock);
    indic__unlock(&context->lock);
    if (widths != stack_widths) free(widths);
}

void indic_table(const char *const *headers, const char *const *rows,
                 size_t num_rows, size_t num_cols) {
    indic_context_table(&indic__default_context, headers, rows, num_rows,
                        num_cols);
}

/* Interactive prompts */
int indic_context_confirm(indic_context *context, const char *prompt,
                          int default_yes) {
    FILE *out;
    char line[128];
    size_t i = 0;
    char c;

    if (!context) return -1;
    indic__lock(&context->lock);
    out = indic__output_stream(context);
    indic__lock(&indic__output_lock);
    if (context->ansi_on && context->active_line_len > 0)
        fputs("\r\033[K", out);
    fprintf(out, "%s %s ", prompt ? prompt : "Continue?",
            default_yes ? "[Y/n]" : "[y/N]");
    fflush(out);
    indic__unlock(&indic__output_lock);
    indic__unlock(&context->lock);

    if (!fgets(line, sizeof line, stdin)) return -1;
    while (line[i] == ' ' || line[i] == '\t') i++;
    c = line[i];
    if (c == '\0' || c == '\n' || c == '\r')
        return default_yes ? 1 : 0;
    if (c == 'y' || c == 'Y') return 1;
    if (c == 'n' || c == 'N') return 0;
    return default_yes ? 1 : 0;
}

int indic_confirm(const char *prompt, int default_yes) {
    return indic_context_confirm(&indic__default_context, prompt, default_yes);
}

int indic_context_prompt_secret(indic_context *context, const char *prompt,
                                char *buf, size_t buf_size) {
    FILE *out;
    size_t len;
    int tty_in = 0;
#ifdef _WIN32
    HANDLE h_in = INVALID_HANDLE_VALUE;
    DWORD old_mode = 0;
#else
    struct termios oldt, newt;
#endif

    if (!context || !buf || buf_size == 0) return -1;
    buf[0] = '\0';

    indic__lock(&context->lock);
    out = indic__output_stream(context);
    indic__lock(&indic__output_lock);
    if (context->ansi_on && context->active_line_len > 0)
        fputs("\r\033[K", out);
    if (prompt) fputs(prompt, out);
    fflush(out);
    indic__unlock(&indic__output_lock);
    indic__unlock(&context->lock);

#ifdef _WIN32
    h_in = GetStdHandle(STD_INPUT_HANDLE);
    if (h_in != INVALID_HANDLE_VALUE && GetConsoleMode(h_in, &old_mode)) {
        tty_in = 1;
        SetConsoleMode(h_in, old_mode & ~(DWORD)ENABLE_ECHO_INPUT);
    }
#else
    if (isatty(STDIN_FILENO) && tcgetattr(STDIN_FILENO, &oldt) == 0) {
        tty_in = 1;
        newt = oldt;
        newt.c_lflag &= ~(tcflag_t)ECHO;
        tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    }
#endif

    if (!fgets(buf, (int)buf_size, stdin)) {
#ifdef _WIN32
        if (tty_in) SetConsoleMode(h_in, old_mode);
#else
        if (tty_in) tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
#endif
        buf[0] = '\0';
        return -1;
    }

#ifdef _WIN32
    if (tty_in) SetConsoleMode(h_in, old_mode);
#else
    if (tty_in) tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
#endif

    if (tty_in) {
        indic__lock(&indic__output_lock);
        fputc('\n', out);
        fflush(out);
        indic__unlock(&indic__output_lock);
    }

    len = strlen(buf);
    while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r'))
        buf[--len] = '\0';
    return 0;
}

int indic_prompt_secret(const char *prompt, char *buf, size_t buf_size) {
    return indic_context_prompt_secret(&indic__default_context, prompt, buf,
                                       buf_size);
}

#ifdef __cplusplus
}
#endif

#endif /* INDIC_IMPLEMENTATION_INCLUDED */
#endif /* INDIC_IMPLEMENTATION */
