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
  #include <time.h>
  #include <sched.h>
  #ifndef INDIC_ISATTY
    #define INDIC_ISATTY(f) isatty(fileno(f))
  #endif
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define INDIC_RESET    "\033[0m"
#define INDIC_BOLD     "\033[1m"
#define INDIC_DIM      "\033[2m"
#define INDIC_RED      "\033[31m"
#define INDIC_GREEN    "\033[32m"
#define INDIC_YELLOW   "\033[33m"
#define INDIC_BLUE     "\033[34m"
#define INDIC_MAGENTA  "\033[35m"
#define INDIC_CYAN     "\033[36m"
#define INDIC_WHITE    "\033[37m"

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
void indic_context_cursor_hide(indic_context *context);
void indic_context_cursor_show(indic_context *context);
int indic_context_term_width(indic_context *context);

int indic_set_output(FILE *output);
int indic_set_flags(unsigned flags);
unsigned indic_get_flags(void);
int indic_init(void);
const char *indic_style(const char *s);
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
void indic_progress_reset(void);
void indic_context_progress_update(indic_context *context, const char *label,
                                   double fraction);
void indic_context_progress_update_ex(indic_context *context, const char *label,
                                      double fraction,
                                      const indic_progress_options *options);
void indic_context_progress_reset(indic_context *context);

// Spinner
char indic_spinner_frame(int tick);

void indic_context_spinner_tick(indic_context *context, const char *msg);
void indic_context_spinner_done(indic_context *context, const char *msg);
void indic_spinner_tick(const char *msg);
void indic_spinner_done(const char *msg);

#ifdef __cplusplus
}
#endif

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

struct indic_context {
    FILE *output;
    int ansi_on;
    volatile sig_atomic_t color_on;
    int initialized;
    unsigned flags;
    volatile sig_atomic_t cursor_hidden;
    int spinner_tick;
    int progress_active;
    int progress_tick;
    double progress_started_at;
    volatile int lock;
};


static volatile int indic__output_lock = 0;
static struct indic_context indic__default_context = {
    NULL, 0, 0, 0, INDIC_FLAG_DEFAULT, 0, 0, 0, 0, 0.0, 0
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

static void indic__default_cleanup(void) {
    indic__cleanup_context(&indic__default_context);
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

void indic_cursor_hide(void) { indic_context_cursor_hide(&indic__default_context); }
void indic_cursor_show(void) { indic_context_cursor_show(&indic__default_context); }
int indic_term_width(void) { return indic_context_term_width(&indic__default_context); }

static const char *indic__progress_glyph(unsigned flags, int filled) {
    if (flags & INDIC_FLAG_ASCII) return filled ? "#" : "-";
    return filled ? "\xE2\x96\x88" : "\xE2\x96\x91";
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
    int i, filled;
    char *p;
    size_t needed;

    if (buf && buf_size) buf[0] = '\0';
    needed = indic__progress_str_size(width, flags);
    if (!buf || !needed || buf_size < needed) return -1;

    p = buf;
    if (width < 1) width = 1;
    if (frac != frac || frac < 0) frac = 0; /* NaN and negative values */
    if (frac > 1) frac = 1;
    filled = (int)(frac * width + 0.5);
    *p++ = '[';
    for (i = 0; i < width; i++) {
        const char *s = indic__progress_glyph(flags, i < filled);
        size_t n = strlen(s);
        memcpy(p, s, n);
        p += n;
    }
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

static void indic__context_progress_reset_locked(indic_context *context) {
    context->progress_active = 0;
    context->progress_tick = 0;
    context->progress_started_at = 0.0;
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

void indic_context_progress_update_ex(indic_context *context, const char *label,
                                      double fraction,
                                      const indic_progress_options *options) {
    const char *name = label ? label : "";
    char details[128];
    char line_stack[INDIC__STACK_LINE];
    char *line = line_stack, *p;
    size_t bar_size, line_size, details_bytes;
    size_t label_cols, label_prefix_bytes = 0, label_bytes = 0, sep_bytes = 0;
    int label_ellipsis = 0;
    int req_width = 0, bar_width = 0, show_elapsed = 1, show_eta = 1;
    int indeterminate, complete, i, filled;
    double now, elapsed, eta = 0.0;

    if (!context) return;
    if (options) {
        req_width = options->width;
        show_elapsed = options->show_elapsed != 0;
        show_eta = options->show_eta != 0;
    }
    if (fraction != fraction) fraction = 0.0;
    indeterminate = fraction < 0.0;
    if (!indeterminate && fraction > 1.0) fraction = 1.0;

    indic__lock(&context->lock);
    now = indic__now();
    if (!context->progress_active) {
        context->progress_active = 1;
        context->progress_started_at = now;
    }
    elapsed = now - context->progress_started_at;
    if (elapsed < 0.0) elapsed = 0.0;
    if (indeterminate || fraction <= 0.0 || fraction >= 1.0) show_eta = 0;
    if (show_eta) eta = elapsed * (1.0 - fraction) / fraction;

    indic__build_details(details, sizeof details, show_elapsed, show_eta,
                         elapsed, eta);

    label_cols = indic__label_cols(name);
    if (context->ansi_on) {
        int term_width = indic__context_term_width_locked(context);
        int max_cols = term_width > 1 ? term_width - 1 : 1;
        int bar_chrome = indeterminate ? 2 : 7;
        int min_usable_bar = 4;
        int avail, label_budget;
        size_t used_label_cols;

        details_bytes = strlen(details);
        if (show_eta && bar_chrome + (int)details_bytes + min_usable_bar > max_cols) {
            show_eta = 0;
            indic__build_details(details, sizeof details, show_elapsed, 0,
                                 elapsed, eta);
            details_bytes = strlen(details);
        }
        if (show_elapsed && bar_chrome + (int)details_bytes + min_usable_bar > max_cols) {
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
            int term_width = indic__context_term_width_locked(context);
            bar_width = term_width - 10;
            if (bar_width > 50) bar_width = 50;
            if (bar_width < 10) bar_width = 10;
        }
    }

    bar_size = indic__progress_str_size(bar_width, context->flags);
    if (!bar_size || bar_size > (size_t)-1 - details_bytes ||
        label_bytes + sep_bytes > (size_t)-1 - bar_size - details_bytes) {
        indic__unlock(&context->lock);
        return;
    }
    line_size = label_bytes + sep_bytes + bar_size + details_bytes;
    if (line_size > sizeof line_stack) {
        line = (char *)malloc(line_size);
        if (!line) {
            indic__unlock(&context->lock);
            return;
        }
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
                context->flags, i == context->progress_tick % bar_width);
            size_t glyph_size = strlen(glyph);
            memcpy(p, glyph, glyph_size);
            p += glyph_size;
        }
        *p++ = ']';
        context->progress_tick++;
    } else {
        filled = (int)(fraction * bar_width + 0.5);
        *p++ = '[';
        for (i = 0; i < bar_width; i++) {
            const char *glyph = indic__progress_glyph(context->flags, i < filled);
            size_t glyph_size = strlen(glyph);
            memcpy(p, glyph, glyph_size);
            p += glyph_size;
        }
        snprintf(p, line_size - (size_t)(p - line), "] %3d%%",
                 (int)(fraction * 100.0 + 0.5));
        p += strlen(p);
    }
    memcpy(p, details, details_bytes + 1);

    complete = !indeterminate && fraction >= 1.0;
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
    if (complete) indic__context_progress_reset_locked(context);
    indic__unlock(&context->lock);
}

void indic_progress_update(const char *label, double fraction) {
    indic_context_progress_update(&indic__default_context, label, fraction);
}

void indic_progress_update_ex(const char *label, double fraction,
                              const indic_progress_options *options) {
    indic_context_progress_update_ex(&indic__default_context, label, fraction,
                                     options);
}

char indic_spinner_frame(int tick) {
    static const char frames[4] = { '|', '/', '-', '\\' };
    return frames[((tick % 4) + 4) % 4];
}

void indic_context_spinner_tick(indic_context *context, const char *msg) {
    if (!context) return;
    indic__lock(&context->lock);
    if (context->ansi_on) {
        indic__lock(&indic__output_lock);
        fprintf(indic__output_stream(context), "\r\033[K%c %s",
                indic_spinner_frame(context->spinner_tick++), msg ? msg : "");
        fflush(indic__output_stream(context));
        indic__unlock(&indic__output_lock);
    }
    indic__unlock(&context->lock);
}

void indic_context_spinner_done(indic_context *context, const char *msg) {
    const char *text = msg ? msg : "";
    if (!context) return;
    indic__lock(&context->lock);
    indic__lock(&indic__output_lock);
    if (context->ansi_on)
        fprintf(indic__output_stream(context), "\r\033[K%s\xE2\x9C\x94%s %s\n",
                context->color_on ? INDIC_GREEN : "",
                context->color_on ? INDIC_RESET : "", text);
    else
        fprintf(indic__output_stream(context), "done: %s\n", text);
    fflush(indic__output_stream(context));
    indic__unlock(&indic__output_lock);
    indic__unlock(&context->lock);
}

void indic_spinner_tick(const char *msg) {
    indic_context_spinner_tick(&indic__default_context, msg);
}

void indic_spinner_done(const char *msg) {
    indic_context_spinner_done(&indic__default_context, msg);
}

#ifdef __cplusplus
}
#endif

#endif /* INDIC_IMPLEMENTATION_INCLUDED */
#endif /* INDIC_IMPLEMENTATION */
