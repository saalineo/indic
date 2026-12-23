# indic.h User Guide

This guide explains how to integrate and use indic in a C or C++ project. It
covers terminal setup, colors, progress bars, spinners, cursor control,
contexts, runtime flags, and threading.

For a short feature overview, see the [README](../README.md). Complete
standalone examples live in [`examples/`](../examples/).

## Contents

1. [Integration](#1-integration)
2. [Quick start](#2-quick-start)
3. [Initialization and output](#3-initialization-and-output)
4. [Configuration flags](#4-configuration-flags)
5. [Colors and styles](#5-colors-and-styles)
6. [Progress bars](#6-progress-bars)
7. [Rich progress updates](#7-rich-progress-updates)
8. [Spinners and cursor control](#8-spinners-and-cursor-control)
9. [Contexts, streams, and threads](#9-contexts-streams-and-threads)
10. [Status logging, layout, and prompts](#10-status-logging-layout-and-prompts)
11. [C++ RAII wrappers](#11-c-raii-wrappers)
12. [API reference](#12-api-reference)
13. [Platform notes](#13-platform-notes)
14. [Troubleshooting](#14-troubleshooting)
15. [Building and running the examples](#15-building-and-running-the-examples)

## 1. Integration

indic is a single-header library. You can either compile the implementation in
one of your own translation units, or link the `indic::indic` CMake target.

### 1.1 Header-only use

Place `indic.h` somewhere on your include path. In exactly one source file,
define `INDIC_IMPLEMENTATION` before including it:

```c
/* main.c */
#define INDIC_IMPLEMENTATION
#include "indic.h"

int main(void) {
    indic_init();
    printf(INDIC_PAINT(INDIC_GREEN, "ready\n"));
    return 0;
}
```

Every other source file includes the header normally:

```c
/* worker.c */
#include "indic.h"

void worker(void) {
    printf("%sworking%s\n", indic_style(INDIC_CYAN), indic_style(INDIC_RESET));
}
```

Compile both files together:

```sh
cc -std=c99 -O2 main.c worker.c -o app
```

The same works from C++:

```sh
c++ -std=c++11 -O2 main.cpp worker.cpp -o app
```

Rules to remember:

- Define `INDIC_IMPLEMENTATION` in exactly one translation unit.
- Defining it in two files causes duplicate-symbol linker errors.
- Defining it in none causes undefined-symbol linker errors.
- Compile-time option macros must be defined before the header is included in
  the implementation translation unit.

### 1.2 CMake target with FetchContent

The CMake target compiles `src/indic.c` for you. Do **not** define
`INDIC_IMPLEMENTATION` in your sources when you use it.

```cmake
include(FetchContent)

FetchContent_Declare(
    indic
    GIT_REPOSITORY https://github.com/saalineo/indic.git
    GIT_TAG v0.1.0
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(indic)

add_executable(my_app main.c worker.c)
target_link_libraries(my_app PRIVATE indic::indic)
```

Then include the public header normally:

```c
#include <indic.h>
```

The CMake target does not see macros defined in your source files. Select
those options at runtime instead, before initialization:

```c
indic_set_flags(INDIC_FLAG_ASCII | INDIC_FLAG_FORCE_TTY);
indic_init();
```

### 1.3 Installed package

If indic was installed with CMake, use the standard package lookup:

```cmake
find_package(indic CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE indic::indic)
```

To build and install indic itself:

```sh
cmake -S . -B build
cmake --build build
cmake --install build --prefix /your/prefix
```

### 1.4 CMake with a vendored header

If you prefer to keep `indic.h` in your own tree without the CMake target:

```cmake
add_executable(my_app main.c worker.c)
target_include_directories(my_app PRIVATE third_party/indic)
```

Here `main.c` must define `INDIC_IMPLEMENTATION` as shown in section 1.1.

## 2. Quick start

This complete program initializes indic, prints a styled message, and shows a
30-column progress bar:

```c
#define INDIC_IMPLEMENTATION
#include "indic.h"

int main(void) {
    int i;
    int ansi = indic_init();

    printf("%s%s%s\n",
           indic_style(INDIC_BOLD),
           "indic quick start",
           indic_style(INDIC_RESET));

    if (!ansi)
        puts("ANSI controls are unavailable; only completed progress lines will print.");

    for (i = 0; i <= 100; i++) {
        indic_progress(i / 100.0, 30);
    }

    indic_spinner_tick("Finishing");
    indic_spinner_done("Done");
    return 0;
}
```

`indic_init()` returns `1` when ANSI terminal controls are usable and `0`
otherwise. A return value of `0` is not an error: colors become empty strings
and progress redraws fall back to plain completed lines.

## 3. Initialization and output

Call `indic_init()` once near the start of `main`:

```c
if (!indic_init()) {
    /* Plain-text output is still safe to use. */
}
```

Initialization is cached. Calling `indic_init()` again returns the same result
without re-detecting the terminal.

### 3.1 Choosing the output stream

The default output is `stdout`. To use another stream, set it before
initialization:

```c
if (indic_set_output(stderr) != 0) {
    /* The stream was NULL or indic_init() had already run. */
    return 1;
}
indic_init();
```

The selected stream must remain open until the program exits. For an explicit
context, the stream must remain open until that context is destroyed.

### 3.2 Automatic detection

indic decides whether to emit ANSI control sequences as follows:

1. If `INDIC_FLAG_FORCE_TTY` is set, ANSI controls are treated as available.
2. Otherwise the output must be a terminal (`isatty`) and `TERM` must not be
   `dumb`.
3. Colors additionally require that `NO_COLOR` is not set.
4. `INDIC_FLAG_FORCE_COLOR` enables SGR styles even when ANSI controls are not
   available. It does not enable redraws or cursor control.

On Windows, initialization also enables virtual-terminal processing and the
UTF-8 code page for console handles when possible.

### 3.3 Cleanup

For the default context, `indic_init()` registers cleanup that restores the
cursor and any active styles at normal exit. On POSIX it also restores them
after SIGINT or SIGTERM using async-signal-safe writes, then re-raises the
signal with its default action so the parent still sees termination by that
signal. On Windows it registers a console control handler for Ctrl+C cleanup.

Explicit contexts are cleaned up by `indic_context_destroy()`.

### 3.4 Terminal width

Use `indic_term_width()` to size bars or other terminal output:

```c
int width = indic_term_width();
int bar_width = width > 20 ? width - 20 : 10;

indic_progress(0.5, bar_width);
```

The function returns the terminal width reported by the operating system. If
that is unavailable, it checks the `COLUMNS` environment variable and finally
falls back to `80`. `indic_context_term_width(ctx)` is the context equivalent.

Passing `0` as a progress width is usually simpler than calculating a width
yourself; indic applies the same fallbacks and clamps the bar to the terminal.

## 4. Configuration flags

indic has four compile-time option macros:

| Macro | Effect |
| --- | --- |
| `INDIC_ASCII` | Use `#` and `-` instead of Unicode block/box/spinner glyphs. |
| `INDIC_FORCE_TTY` | Assume the output accepts ANSI controls, bypassing `isatty()` and `TERM=dumb`. |
| `INDIC_FORCE_COLOR` | Emit SGR styles even without ANSI terminal controls. |
| `INDIC_NO_CPP_WRAPPERS` | Disable the `namespace indic` C++ RAII wrappers when compiling as C++. |

They select defaults for the translation unit that owns the implementation.
The same options are available at runtime, which is required when the
implementation is precompiled, such as with the CMake target.

### 4.1 Compile-time defaults

```c
#define INDIC_ASCII
#define INDIC_FORCE_TTY
#define INDIC_IMPLEMENTATION
#include "indic.h"

int main(void) {
    indic_init();
    /* ASCII glyphs and forced ANSI controls are the defaults. */
    return 0;
}
```

Only the implementation translation unit's macros affect rendering. Defining
`INDIC_ASCII` in a different source file does not change an already-compiled
library.

### 4.2 Runtime flags

Use the default-context helpers before `indic_init()`:

```c
indic_set_flags(INDIC_FLAG_ASCII | INDIC_FLAG_FORCE_TTY);
indic_init();
```

Or configure an explicit context before `indic_context_init()`:

```c
indic_context *ctx = indic_context_create(stderr);

if (ctx == NULL)
    return 1;

indic_context_set_flags(ctx, INDIC_FLAG_ASCII | INDIC_FLAG_FORCE_COLOR);
indic_context_init(ctx);
```

Available flags:

| Flag | Effect |
| --- | --- |
| `INDIC_FLAG_NONE` | No forced behavior; automatic detection. |
| `INDIC_FLAG_ASCII` | Use `#` and `-` for progress bars. |
| `INDIC_FLAG_FORCE_TTY` | Treat the output as ANSI-capable. |
| `INDIC_FLAG_FORCE_COLOR` | Emit styles even without ANSI controls. |

`INDIC_FLAG_DEFAULT` expands to the flags implied by the compile-time macros
in the translation unit that includes `indic.h`. Setting flags replaces the
current set, so combine the default with extra flags when needed:

```c
indic_set_flags(INDIC_FLAG_DEFAULT | INDIC_FLAG_FORCE_TTY);
```

Flags must be set before initialization. `indic_set_flags()` and
`indic_context_set_flags()` return `0` on success and `-1` if the context is
already initialized. Use `indic_get_flags()` or
`indic_context_get_flags()` to inspect the current set.

### 4.3 CMake and compile-time macros

A macro defined in your source file does not propagate into the precompiled
`indic::indic` library. If you want to forward it, define it before including
the header and pass `INDIC_FLAG_DEFAULT` at runtime:

```c
#define INDIC_ASCII
#include <indic.h>

int main(void) {
    indic_set_flags(INDIC_FLAG_DEFAULT);
    indic_init();
    return 0;
}
```

For shared configuration, prefer explicit runtime flags over relying on
per-translation-unit macros.

## 5. Colors and styles

indic provides style constants and two ways to apply them.

### 5.1 `INDIC_PAINT` for string literals

```c
printf(INDIC_PAINT(INDIC_GREEN, "ok\n"));
printf(INDIC_PAINT(INDIC_YELLOW, "warning\n"));
printf(INDIC_PAINT(INDIC_RED, "error\n"));
```

`INDIC_PAINT(style, text)` relies on adjacent string-literal concatenation, so
`text` must be a string literal or another literal expression. It always emits
raw ANSI escapes, even when output is redirected. Use it only when you know the
destination accepts ANSI.

### 5.2 `indic_style` for dynamic text

`indic_style()` returns the requested sequence when colors are enabled, or an
empty string otherwise:

```c
static void print_status(const char *message) {
    const char *color = indic_style(INDIC_CYAN);
    const char *reset = indic_style(INDIC_RESET);

    printf("%s%s%s\n", color, message, reset);
}
```

This is the safe form for output that may be piped or captured in a log.

Available styles:

- `INDIC_RED`
- `INDIC_GREEN`
- `INDIC_YELLOW`
- `INDIC_BLUE`
- `INDIC_MAGENTA`
- `INDIC_CYAN`
- `INDIC_WHITE`
- `INDIC_BOLD`
- `INDIC_DIM`
- `INDIC_RESET`

`indic_context_style(context, style)` is the context equivalent.

`NO_COLOR` disables styles returned by `indic_style()` but cannot affect the raw
escapes emitted by `INDIC_PAINT`. Setting `INDIC_FLAG_FORCE_COLOR` does not
override `NO_COLOR`.

## 6. Progress bars

### 6.1 Redrawing a bar

```c
int i;
const int total = 100;

for (i = 1; i <= total; i++) {
    /* Do one unit of work here. */
    indic_progress((double)i / total, 30);
}
```

`indic_progress(fraction, width)`:

- Clamps `fraction` to the range `0.0` to `1.0`.
- Treats NaN and negative values as `0.0`.
- Redraws the line in place when ANSI controls are available.
- Prints a newline when `fraction` reaches `1.0`.
- Writes only the completed line when ANSI controls are unavailable, which
  keeps redirected logs readable.

Pass `0` as the width to fit the terminal:

```c
indic_progress(0.5, 0);
```

### 6.2 Building a progress string

Use the string API when you want to place the bar inside another line or log
message.

```c
const int width = 30;
size_t size = indic_progress_str_size(width);
char *bar;

if (size == 0)
    return 1;

bar = (char *)malloc(size);
if (bar == NULL)
    return 1;

if (indic_progress_str(bar, size, 0.5, width) == 0) {
    printf("Download: %s\n", bar);
}

free(bar);
```

`indic_progress_str_size(width)` returns the exact buffer size needed,
including the terminating NUL. It returns `0` if the width cannot be
represented safely.

`indic_progress_str(buf, buf_size, fraction, width)` returns `0` on success. It
returns `-1` and leaves the buffer empty if the buffer is invalid or too small.

The generated string looks like this:

```text
[███████████████░░░░░░░░░░░░░░░]  50%
```

With `INDIC_FLAG_ASCII`, the same bar uses `#` and `-` and therefore needs a
smaller buffer:

```text
[###############---------------]  50%
```

Always call `indic_progress_str_size()` after configuring the flags. The
string helpers follow the default context's flags and do not require
`indic_init()`.

### 6.3 Context version

`indic_context_progress(context, fraction, width)` is the context equivalent
of `indic_progress()`. It uses that context's output stream and flags.

## 7. Rich progress updates

Rich updates add a label and optional elapsed time and ETA.

```c
int i;
const int total = 250;

indic_progress_update("Downloading", 0.0);

for (i = 1; i <= total; i++) {
    /* Process one item. */
    indic_progress_update("Downloading", (double)i / total);
}
```

Behavior:

- The first update starts the timer.
- Elapsed time is measured with a monotonic clock, so NTP adjustments and
  suspend/resume do not make it jump.
- A completed update (`fraction >= 1.0`) prints a newline and resets the timer
  for the next run.
- In non-ANSI output, only the completed line is printed.
- Labels are sanitized: control characters are replaced with spaces.
- In ANSI mode, narrow terminals drop the ETA first, then elapsed time, then
  shorten the label with `...`.
- Use width `0` to fit the available terminal width.

### 7.1 Indeterminate progress

When the amount of work is unknown, pass `INDIC_PROGRESS_INDETERMINATE`:

```c
indic_progress_update("Waiting for server", INDIC_PROGRESS_INDETERMINATE);
```

The bar animates without an ETA. It never completes on its own; call
`indic_progress_reset()` when the activity finishes.

### 7.2 Options

Use the `_ex` form to control width and time fields:

```c
indic_progress_options options = INDIC_PROGRESS_OPTIONS_INIT;

options.width = 24;
options.show_eta = 0;

indic_progress_update_ex("Uploading", 0.42, &options);
```

`INDIC_PROGRESS_OPTIONS_INIT` sets:

- `width = 0` (fit the terminal)
- `show_elapsed = 1`
- `show_eta = 1`

Set `show_elapsed` or `show_eta` to `0` to hide that field.

### 7.3 Resetting the timer

```c
indic_progress_reset();
```

This clears the active progress state so the next update starts a fresh timer.

### 7.4 Byte-rate progress and EMA ETA

For downloads, copies, or streaming transfers, `indic_progress_bytes()`
formats human-readable byte counts (`B`, `KB`, `MB`, `GB`, `TB`), throughput
(`MB/s`), and an EMA-smoothed ETA that adapts to stalls and bursts:

```c
indic_progress_bytes("Downloading", done_bytes, total_bytes);
```

Example output:

```text
Downloading [███▌      ]  18% | 14.2 MB / 80.0 MB | 3.4 MB/s | eta 00:00:19
```

- Pass `total_bytes = 0` to render an indeterminate bar with total bytes
  transferred and current throughput.
- When `INDIC_ASCII` / `INDIC_FLAG_ASCII` is off, all progress bars render with
  8-step fractional sub-character blocks (`▏▎▍▌▋▊▉█`) for smoother visual
  updates.

### 7.5 Context versions

- `indic_context_progress_update(ctx, label, fraction)`
- `indic_context_progress_update_ex(ctx, label, fraction, options)`
- `indic_context_progress_bytes(ctx, label, done_bytes, total_bytes)`
- `indic_context_progress_bytes_ex(ctx, label, done_bytes, total_bytes, options)`
- `indic_context_progress_reset(ctx)`

These behave like the default-context functions but use the context's stream
and independent timer.

## 8. Spinners and cursor control

### 8.1 Spinner

```c
indic_spinner_tick("Connecting");
/* Repeat at a regular interval while work is in progress. */
indic_spinner_tick("Connecting");
indic_spinner_done("Connected");
```

- `indic_spinner_tick()` redraws a spinner frame only when ANSI controls are
  available, and auto-throttles redraws to at most 20 FPS by default so tight
  loops do not flicker or bottleneck on I/O.
- `indic_spinner_done()`, `indic_spinner_fail()`, and `indic_spinner_warn()`
  print a completion line immediately in both ANSI (`✔` green, `✘` red, `!`
  yellow) and plain mode (`done:`, `fail:`, `warn:`), and reset spinner state.
- The spinner style, frame counter, and throttle rate are per context.

A typical loop calls `indic_spinner_tick()` after each chunk of work:

```c
indic_spinner_set_style(INDIC_SPINNER_BRAILLE);
for (i = 0; i < 40; i++) {
    /* Do one chunk of work; auto-throttling keeps redraws at <= 20 FPS. */
    indic_spinner_tick("Waiting for build");
}
indic_spinner_done("Build finished");
```

Preset styles:

- `INDIC_SPINNER_LINE`: `| / - \` (default)
- `INDIC_SPINNER_BRAILLE`: `⠋⠙⠹⠸⠼⠴⠦⠧⠇⠏` (falls back to line when `INDIC_FLAG_ASCII` is set)
- `INDIC_SPINNER_DOTS`: `.  `, `.. `, `...`, `   `
- `INDIC_SPINNER_PULSE`: `█ ▓ ▒ ░ ▒ ▓` (`# = -   - =` when `INDIC_FLAG_ASCII` is set)
- `INDIC_SPINNER_BOUNCING`: `[=   ]`, `[ =  ]`, `[  = ]`, `[   =]`, `[  = ]`, `[ =  ]`

You can also supply a custom frame array (copied internally) or adjust the
throttle rate:

```c
const char *frames[] = { "(o )", "( o)", "(o )", "( O)" };
indic_spinner_set_frames(frames, 4);
indic_spinner_set_fps(15); /* or 0 to disable throttling */
```

If you want to draw frames yourself, `indic_spinner_frame(tick)` returns the
single-character line frame and `indic_spinner_frame_str(style, tick)` returns
the frame string for any preset style:

```c
putchar(indic_spinner_frame(i));
printf("%s ", indic_spinner_frame_str(INDIC_SPINNER_BRAILLE, i));
```

### 8.2 Cursor

```c
indic_cursor_hide();
/* Redraw or animate something here. */
indic_cursor_show();
```

Cursor control requires ANSI support. If the program exits while the cursor is
hidden, cleanup registered by `indic_init()` restores it. An explicit context
restores it in `indic_context_destroy()`.

Avoid leaving the cursor hidden when the process may terminate abnormally
without running cleanup. For long-running applications, install your own
cleanup path where appropriate.

## 9. Contexts, streams, and threads

The functions that do not take an `indic_context *` parameter operate on one
process-wide default context, except for the context-free progress-string and
spinner-frame helpers listed below.

Create a context when a component needs:

- Its own output stream.
- Its own spinner frame counter and progress timer.
- Independent runtime flags.
- Cleanup independent of the process-wide context.

### 9.1 Creating and using a context

```c
FILE *log = fopen("build.log", "w");
indic_context *ctx;

if (log == NULL)
    return 1;

ctx = indic_context_create(log);
if (ctx == NULL) {
    fclose(log);
    return 1;
}

indic_context_set_flags(ctx, INDIC_FLAG_ASCII);
indic_context_init(ctx);

indic_context_progress_update(ctx, "Compiling", 0.25);
indic_context_spinner_tick(ctx, "Compiling");
indic_context_spinner_done(ctx, "Compiled");

indic_context_destroy(ctx);
fclose(log);
```

`indic_context_create()` requires an open stream. `indic_context_destroy()`
cleans up the cursor and styles for that context and releases it. Do not use
the context after destroying it, and keep its stream open until then.

### 9.2 Changing output and flags

Both settings are only allowed before initialization:

```c
ctx = indic_context_create(stdout);

if (indic_context_set_output(ctx, stderr) != 0) {
    /* Context was already initialized. */
}

if (indic_context_set_flags(ctx, INDIC_FLAG_FORCE_TTY) != 0) {
    /* Context was already initialized. */
}
```

### 9.3 Default-context and context equivalents

| Default context | Explicit context |
| --- | --- |
| `indic_set_output` | `indic_context_set_output` |
| `indic_set_flags` | `indic_context_set_flags` |
| `indic_get_flags` | `indic_context_get_flags` |
| `indic_init` | `indic_context_init` |
| `indic_style` | `indic_context_style` |
| `indic_cursor_hide` | `indic_context_cursor_hide` |
| `indic_cursor_show` | `indic_context_cursor_show` |
| `indic_term_width` | `indic_context_term_width` |
| `indic_progress` | `indic_context_progress` |
| `indic_progress_update` | `indic_context_progress_update` |
| `indic_progress_update_ex` | `indic_context_progress_update_ex` |
| `indic_progress_bytes` | `indic_context_progress_bytes` |
| `indic_progress_bytes_ex` | `indic_context_progress_bytes_ex` |
| `indic_progress_reset` | `indic_context_progress_reset` |
| `indic_spinner_set_style` | `indic_context_spinner_set_style` |
| `indic_spinner_set_frames` | `indic_context_spinner_set_frames` |
| `indic_spinner_set_fps` | `indic_context_spinner_set_fps` |
| `indic_spinner_tick` | `indic_context_spinner_tick` |
| `indic_spinner_done` | `indic_context_spinner_done` |
| `indic_spinner_fail` | `indic_context_spinner_fail` |
| `indic_spinner_warn` | `indic_context_spinner_warn` |
| `indic_log_info` | `indic_context_log_info` |
| `indic_log_warn` | `indic_context_log_warn` |
| `indic_log_error` | `indic_context_log_error` |
| `indic_log_ok` | `indic_context_log_ok` |
| `indic_hr` | `indic_context_hr` |
| `indic_kv` | `indic_context_kv` |
| `indic_table` | `indic_context_table` |
| `indic_confirm` | `indic_context_confirm` |
| `indic_prompt_secret` | `indic_context_prompt_secret` |

These functions do not need a context:

- `indic_progress_str_size`
- `indic_progress_str`
- `indic_spinner_frame`
- `indic_spinner_frame_str`

`indic_progress_str` follows the default context's flags.

### 9.4 Thread safety

Calls that share one context are thread-safe. Indic serializes each complete
terminal write across contexts, including contexts that target the same stream.
This prevents interleaved escape sequences.

It is not a multi-line terminal layout manager on its own: two standalone contexts
writing to the same terminal still redraw the same line. Use `indic_multi`
(see below) when you want stacked live progress bars or spinners on one
terminal.

Additional rules:

- Do not destroy a context while other threads are using it.
- Direct writes such as `fprintf()` are outside Indic's lock. Synchronize them
  yourself if they share the stream.
- Configure output and flags before starting worker threads that use the
  context.

## 10. Status logging, layout, and prompts

### 10.1 Status logging

`indic_log_info()`, `indic_log_warn()`, `indic_log_error()`, and
`indic_log_ok()` accept `printf`-style format strings and automatically
preserve any active spinner or progress line:

```c
indic_progress_update("Uploading", 0.5);
indic_log_info("Connected to %s", host);
indic_log_warn("Retrying chunk %d", 3);
```

In ANSI mode, the active bar is cleared (`\r\033[K`), the log line is printed,
and the active bar or spinner is re-rendered below it:

```text
ℹ Connected to eu-west-1
! Retrying chunk 3
Uploading [█████░░░░░]  50% | elapsed 00:00:02 | eta 00:00:02
```

In plain (non-ANSI) mode, log lines are prefixed with `[info]`, `[warn]`,
`[error]`, or `[ok]`.

### 10.2 Horizontal rules, key-value lists, and tables

All layout primitives respect `indic_term_width()`, `INDIC_FLAG_ASCII`, and
active spinner/progress lines:

```c
const char *keys[] = { "Host", "Port" };
const char *vals[] = { "api.example.com", "8443" };
const char *headers[] = { "Service", "Status" };
const char *rows[] = { "auth", "ok", "billing", "warn" };

indic_hr("Summary");
indic_kv(keys, vals, 2);
indic_table(headers, rows, 2, 2);
```

Rendered output:

```text
── Summary ────────────────────────────────────────────────────────────────────
Host : api.example.com
Port : 8443
Service │ Status
────────┼───────
auth    │ ok
billing │ warn
```

### 10.3 Interactive prompts

- `indic_confirm(prompt, default_yes)` prints `[Y/n]` (when `default_yes != 0`)
  or `[y/N]` (when `default_yes == 0`) and returns `1` for yes, `0` for no, or
  `-1` on EOF.
- `indic_prompt_secret(prompt, buf, buf_size)` disables terminal echo
  (`termios` `ECHO` on POSIX, `SetConsoleMode` `ENABLE_ECHO_INPUT` on Windows)
  while reading into `buf`, restores echo, and strips trailing `\r`/`\n`.

```c
char password[128];
if (indic_confirm("Deploy to production?", 0) == 1) {
    if (indic_prompt_secret("Token: ", password, sizeof password) == 0) {
        /* use password */
    }
}
```

## 11. C++ RAII wrappers

When compiled as C++ (unless `INDIC_NO_CPP_WRAPPERS` is defined), `indic.h`
exposes four non-copyable RAII classes in `namespace indic`:

```cpp
{
    indic::Context ctx(stdout);
    indic::CursorGuard cursor(ctx);          // hides now, shows on scope exit
    indic::Spinner spin(ctx, "Complete", INDIC_SPINNER_BRAILLE);
    spin.tick("Working...");

    indic::ProgressBar bar(ctx, "Upload");
    bar.bytes(done, total);                  // resets bar on scope exit if < 100%
} // <-- cursor restored, spin.done("Complete") called, ctx destroyed
```

- `indic::Context` — owns an `indic_context *` and calls
  `indic_context_destroy()` on destruction.
- `indic::CursorGuard` — hides the cursor on construction and calls
  `indic_cursor_show()` / `indic_context_cursor_show()` on destruction (or
  early via `show()`).
- `indic::Spinner` — calls `done()` on scope exit unless `done()`, `fail()`, or
  `warn()` was already called.
- `indic::ProgressBar` — wraps `update()` and `bytes()`, calling `reset()` on
  scope exit if the bar is still active.

## 12. API reference

### 12.1 Types and constants

```c
typedef struct indic_context indic_context;

typedef struct indic_progress_options {
    int width;
    int show_elapsed;
    int show_eta;
} indic_progress_options;

#define INDIC_PROGRESS_OPTIONS_INIT { 0, 1, 1 }
#define INDIC_PROGRESS_INDETERMINATE (-1.0)

#define INDIC_FLAG_NONE        0u
#define INDIC_FLAG_ASCII       (1u << 0)
#define INDIC_FLAG_FORCE_TTY   (1u << 1)
#define INDIC_FLAG_FORCE_COLOR (1u << 2)

/* INDIC_FLAG_DEFAULT expands to the compile-time macro defaults. */
```

### 12.2 Initialization and configuration

```c
int indic_init(void);
int indic_set_output(FILE *output);
int indic_set_flags(unsigned flags);
unsigned indic_get_flags(void);

indic_context *indic_context_create(FILE *output);
void indic_context_destroy(indic_context *context);
int indic_context_set_output(indic_context *context, FILE *output);
int indic_context_set_flags(indic_context *context, unsigned flags);
unsigned indic_context_get_flags(indic_context *context);
int indic_context_init(indic_context *context);
```

### 12.3 Styles and terminal information

```c
/* Style macros: INDIC_RESET, INDIC_BOLD, INDIC_DIM, INDIC_ITALIC,
 * INDIC_UNDERLINE, INDIC_REVERSE, INDIC_BLACK..INDIC_WHITE,
 * INDIC_BG_BLACK..INDIC_BG_WHITE */
const char *indic_style(const char *s);
const char *indic_context_style(indic_context *context, const char *s);

const char *indic_rgb(int r, int g, int b);
const char *indic_bg_rgb(int r, int g, int b);
const char *indic_color256(int code);
const char *indic_bg_color256(int code);
const char *indic_context_rgb(indic_context *context, int r, int g, int b);
const char *indic_context_bg_rgb(indic_context *context, int r, int g, int b);
const char *indic_context_color256(indic_context *context, int code);
const char *indic_context_bg_color256(indic_context *context, int code);

int indic_rgb_str(char *buf, size_t buf_size, int r, int g, int b);
int indic_bg_rgb_str(char *buf, size_t buf_size, int r, int g, int b);
int indic_color256_str(char *buf, size_t buf_size, int code);
int indic_bg_color256_str(char *buf, size_t buf_size, int code);
int indic_context_rgb_str(indic_context *context, char *buf, size_t buf_size,
                          int r, int g, int b);
int indic_context_bg_rgb_str(indic_context *context, char *buf, size_t buf_size,
                             int r, int g, int b);
int indic_context_color256_str(indic_context *context, char *buf,
                               size_t buf_size, int code);
int indic_context_bg_color256_str(indic_context *context, char *buf,
                                  size_t buf_size, int code);

int indic_printf(const char *style, const char *fmt, ...);
int indic_eprintf(const char *style, const char *fmt, ...);
int indic_vprintf(const char *style, const char *fmt, va_list ap);
int indic_context_printf(indic_context *context, const char *style,
                         const char *fmt, ...);
int indic_context_vprintf(indic_context *context, const char *style,
                          const char *fmt, va_list ap);

int indic_term_width(void);
int indic_context_term_width(indic_context *context);
```

### 12.4 Progress bars

```c
size_t indic_progress_str_size(int width);
int indic_progress_str(char *buf, size_t buf_size, double frac, int width);

void indic_progress(double frac, int width);
void indic_context_progress(indic_context *context, double frac, int width);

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
void indic_context_progress_update_ex(indic_context *context,
                                      const char *label, double fraction,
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
```

### 12.5 Spinner and cursor

```c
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

int indic_spinner_set_style(indic_spinner_style style);
int indic_spinner_set_frames(const char *const *frames, size_t count);
void indic_spinner_set_fps(int fps);
void indic_spinner_tick(const char *msg);
void indic_spinner_done(const char *msg);
void indic_spinner_fail(const char *msg);
void indic_spinner_warn(const char *msg);

int indic_context_spinner_set_style(indic_context *context,
                                    indic_spinner_style style);
int indic_context_spinner_set_frames(indic_context *context,
                                     const char *const *frames, size_t count);
void indic_context_spinner_set_fps(indic_context *context, int fps);
void indic_context_spinner_tick(indic_context *context, const char *msg);
void indic_context_spinner_done(indic_context *context, const char *msg);
void indic_context_spinner_fail(indic_context *context, const char *msg);
void indic_context_spinner_warn(indic_context *context, const char *msg);

void indic_cursor_hide(void);
void indic_cursor_show(void);
void indic_context_cursor_hide(indic_context *context);
void indic_context_cursor_show(indic_context *context);
```

### 12.6 Multi-line progress and spinners

```c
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
```

### 12.7 Status logging, layout primitives, and prompts

```c
void indic_log_info(const char *fmt, ...);
void indic_log_warn(const char *fmt, ...);
void indic_log_error(const char *fmt, ...);
void indic_log_ok(const char *fmt, ...);
void indic_context_log_info(indic_context *context, const char *fmt, ...);
void indic_context_log_warn(indic_context *context, const char *fmt, ...);
void indic_context_log_error(indic_context *context, const char *fmt, ...);
void indic_context_log_ok(indic_context *context, const char *fmt, ...);

void indic_hr(const char *title);
void indic_context_hr(indic_context *context, const char *title);
void indic_kv(const char *const *keys, const char *const *values,
              size_t count);
void indic_context_kv(indic_context *context, const char *const *keys,
                      const char *const *values, size_t count);
void indic_table(const char *const *headers, const char *const *rows,
                 size_t num_rows, size_t num_cols);
void indic_context_table(indic_context *context, const char *const *headers,
                         const char *const *rows, size_t num_rows,
                         size_t num_cols);

int indic_confirm(const char *prompt, int default_yes);
int indic_context_confirm(indic_context *context, const char *prompt,
                          int default_yes);
int indic_prompt_secret(const char *prompt, char *buf, size_t buf_size);
int indic_context_prompt_secret(indic_context *context, const char *prompt,
                                char *buf, size_t buf_size);
```

### 12.8 C++ RAII wrappers

When compiled as C++ (unless `INDIC_NO_CPP_WRAPPERS` is defined), `indic.h`
provides lightweight non-copyable RAII wrappers in `namespace indic`:

- `indic::Context` — creates/initializes an `indic_context` and calls
  `indic_context_destroy()` on destruction.
- `indic::CursorGuard` — hides the cursor on construction and calls
  `indic_cursor_show()` / `indic_context_cursor_show()` on destruction.
- `indic::Spinner` — automatically calls `done()` on scope exit unless
  `done()`, `fail()`, or `warn()` was already called.
- `indic::ProgressBar` — wraps `update()` and `bytes()`, resetting active
  progress state on destruction if not yet completed.

## 13. Platform notes

### POSIX (Linux and macOS)

- ANSI detection uses `isatty()` and `TERM`.
- Progress timing uses `clock_gettime(CLOCK_MONOTONIC, ...)`.
- SIGINT/SIGTERM cleanup uses async-signal-safe `write()`, `signal()`,
  `raise()`, and `_exit()`. The default action is restored and the signal is
  re-raised, preserving the parent-visible wait status.
- On glibc versions older than 2.17, linking may require `-lrt` for
  `clock_gettime()`.

### Windows

- `indic_init()` enables virtual-terminal processing for console handles when
  possible.
- Console output is switched to UTF-8 so block glyphs render correctly.
- A console control handler restores the cursor and resets styles on Ctrl+C.
- Progress timing uses `QueryPerformanceCounter()`.
- Redirected output is not a console; use runtime flags if the destination
  accepts ANSI.

### Terminal fonts

Unicode block glyphs (`█` and `░`) require a font and locale that support
them. If output looks garbled, enable `INDIC_FLAG_ASCII`.

## 14. Troubleshooting

| Symptom | Cause and fix |
| --- | --- |
| No colors when output is piped | Expected. Progress redraws and colors require a terminal. Use `INDIC_FLAG_FORCE_TTY` only if the destination accepts ANSI, or `INDIC_FLAG_FORCE_COLOR` for styles alone. |
| No colors in a CI log | `NO_COLOR` or `TERM=dumb` may be set. Remove it or force the desired behavior explicitly. |
| `indic_set_flags()` returns `-1` | Initialization already ran. Set flags before `indic_init()` or `indic_context_init()`. |
| `indic_context_set_output()` returns `-1` | The context was already initialized, or the stream was `NULL`. |
| Compile-time macros do not work with CMake | The library is precompiled separately. Use `indic_set_flags()` at runtime, or pass `INDIC_FLAG_DEFAULT` to forward macros from your translation unit. |
| Duplicate-symbol linker errors | `INDIC_IMPLEMENTATION` is defined in more than one translation unit. |
| Undefined-symbol linker errors | No translation unit defines `INDIC_IMPLEMENTATION`, and the CMake target is not linked. |
| Progress bar leaves wrapped lines | The width is too large for the terminal. Pass `0` to fit, or use a smaller width. |
| Progress bar does not animate | The output is not ANSI-capable. In plain mode, indic prints only the completed line. |
| Unicode bar looks broken | The terminal or font lacks UTF-8 block glyphs. Set `INDIC_FLAG_ASCII`. |
| Cursor remains hidden | Cleanup did not run. Call `indic_cursor_show()` or destroy the context; for explicit contexts, prefer `indic_context_destroy()`. |

## 15. Building and running the examples

From the repository root:

```sh
make            # build the demo and run the C/C++ test suites
make examples   # build every standalone example
make example-progress
./example-progress
make clean
```

The standalone examples are listed in [`examples/`](../examples/). See
[`tests/`](../tests/) for focused tests covering contexts, flags, progress
layout, terminal detection, threading, and signal cleanup.

## License

MIT. See [LICENSE](../LICENSE).
