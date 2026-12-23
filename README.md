# indic

indic is a single-header C/C++ library for terminal feedback: colors,
8x-smooth progress bars, spinners, cursor control, status logging, layout
primitives, interactive prompts, and multi-line dashboards — with zero
dependencies beyond the C standard library and OS terminal headers.

```text
── Deploy v2.4.0 ──────────────────────────────────────────────────────────────
✔ Connected to eu-west-1
ℹ Mirror latency: 18 ms
Name        │ Version │ Status
────────────┼─────────┼───────
api-gateway │ 2.4.0   │ ready
worker-pool │ 2.4.0   │ ready

Upload [████████████▋       ]  63% | 50.4 MB / 80.0 MB | 12.6 MB/s | eta 00:00:02
⠋ Running post-deploy health checks...
```

## How `indic` adapts to its environment

Every call flows through a context (`indic_context`, or the process-wide default
context) that inspects the output stream once at `indic_init()`:

```text
                   ┌── TTY & TERM != "dumb" ──▶ ANSI Mode (in-place \r\033[K, cursor, live bars)
indic_init() ──────┤
                   └── Pipe / File / "dumb" ──▶ Plain Mode (no escape codes, final lines only)

                   ┌── NO_COLOR unset ────────▶ SGR Colors & Styles ON
                   └── NO_COLOR set ──────────▶ SGR Colors OFF (spinners & bars still animate)
```

## Quick start

```c
#define INDIC_IMPLEMENTATION
#include "indic.h"

int main(void) {
    indic_init();
    indic_hr("Build");
    indic_log_info("Compiling sources...");
    indic_spinner_set_style(INDIC_SPINNER_BRAILLE);
    indic_spinner_tick("Linking binary");
    indic_spinner_done("Build complete");
    return 0;
}
```

---

## Visual feature guide

### 1. Terminal colors and text styles

indic covers standard ANSI colors, text attributes, 256-color palettes, and
24-bit truecolor, and automatically strips escape sequences when output is piped
or `NO_COLOR` is set.

| Category | Macros / Functions |
| --- | --- |
| **Foreground (8)** | `INDIC_BLACK`, `INDIC_RED`, `INDIC_GREEN`, `INDIC_YELLOW`, `INDIC_BLUE`, `INDIC_MAGENTA`, `INDIC_CYAN`, `INDIC_WHITE` |
| **Background (8)** | `INDIC_BG_BLACK`, `INDIC_BG_RED`, `INDIC_BG_GREEN`, `INDIC_BG_YELLOW`, `INDIC_BG_BLUE`, `INDIC_BG_MAGENTA`, `INDIC_BG_CYAN`, `INDIC_BG_WHITE` |
| **Attributes** | `INDIC_BOLD`, `INDIC_DIM`, `INDIC_ITALIC`, `INDIC_UNDERLINE`, `INDIC_REVERSE`, `INDIC_RESET` |
| **256-color** | `indic_color256(code)`, `indic_bg_color256(code)` (+ `*_str()` thread-safe buffer variants) |
| **24-bit RGB** | `indic_rgb(r, g, b)`, `indic_bg_rgb(r, g, b)` (+ `*_str()` thread-safe buffer variants) |
| **Formatting** | `INDIC_PAINT(style, text)`, `indic_style(style)`, `indic_printf()`, `indic_eprintf()`, `indic_vprintf()` |

```c
indic_printf(INDIC_BOLD INDIC_GREEN, "✔ OK: ");
indic_printf(indic_rgb(255, 165, 0), "custom truecolor notice\n");
```

### 2. Progress bars (8x smoother + EMA throughput)

#### Sub-character precision (`▏▎▍▌▋▊▉█`)

Instead of jumping a full character at a time, indic subdivides each cell
into **8 steps** when `INDIC_ASCII` / `INDIC_FLAG_ASCII` is off:

```text
Coarse (1 step/cell):   [███░░░░░░░]  36%   ──▶ jumps abruptly
8x Smooth (8 steps):    [███▌░░░░░░]  36%   ──▶ ▏ ▎ ▍ ▌ ▋ ▊ ▉ █
ASCII fallback:         [###-------]  36%   ──▶ # and -
```

#### Byte-rate progress and EMA ETA

`indic_progress_bytes(label, done_bytes, total_bytes)` formats human-readable
units (`B`, `KB`, `MB`, `GB`, `TB`) and uses an **Exponential Moving Average
(EMA)** for speed and ETA so stalls and bursts are reflected quickly instead of
being buried in a cumulative average:

```text
Downloading [███▌                ]  18% | 14.2 MB / 80.0 MB | 3.4 MB/s | eta 00:00:19
└────┬────┘ └─────────┬──────────┘ └─┬─┘   └───────┬───────┘   └───┬──┘   └────┬─────┘
   label         8x smooth bar      pct       done / total     EMA rate    EMA ETA
```

- Pass `total_bytes = 0` for an indeterminate activity bar with live byte count
  and throughput.
- On narrow terminals, `indic` automatically trims fields from right to left
  (ETA → elapsed/rate → label `...`) so lines never wrap awkwardly.

### 3. Spinners and completion states

#### Preset styles and custom frames

| Style | Frames | Notes |
| --- | --- | --- |
| `INDIC_SPINNER_LINE` | `\|` `/` `-` `\` | Default; works everywhere |
| `INDIC_SPINNER_BRAILLE` | `⠋` `⠙` `⠹` `⠸` `⠼` `⠴` `⠦` `⠧` `⠇` `⠏` | Falls back to line in ASCII mode |
| `INDIC_SPINNER_DOTS` | `.  ` `.. ` `...` `   ` | Fixed-width so text never jitters |
| `INDIC_SPINNER_PULSE` | `█` `▓` `▒` `░` `▒` `▓` | Uses `#` `=` `-` ` ` in ASCII mode |
| `INDIC_SPINNER_BOUNCING` | `[=   ]` `[ =  ]` `[  = ]` `[   =]` | Fixed-width bouncing bar |
| `INDIC_SPINNER_CUSTOM` | User `const char *const *` array | Deep-copied via `indic_spinner_set_frames()` |

#### Auto-throttling & completion helpers

```text
Tight loop (1,000,000 calls/sec) ──▶ [ 20 FPS Throttle ] ──▶ Smooth 50ms redraws (zero flicker)
                                                                      │
         ┌────────────────────┬───────────────────┐                   ▼
   indic_spinner_done   indic_spinner_fail  indic_spinner_warn   Flushes immediately
   ✔ Connected          ✘ Connection failed ! Retrying in 5s     & resets spinner
   (green / done:)      (red / fail:)       (yellow / warn:)
```

Adjust the cap anytime with `indic_spinner_set_fps(fps)` (`0` disables
throttling).

### 4. Cursor control and signal-safe cleanup

```text
indic_init() ──▶ indic_cursor_hide() ──▶ [ animations / redraws ]
                      │
                      ├── Normal exit (atexit) ───────────┐
                      └── SIGINT / SIGTERM / Ctrl+C ──────┴──▶ restores cursor (\033[?25h) + INDIC_RESET
```

### 5. Status logging and layout primitives

#### Log helpers that never break active bars

Calling `indic_log_info`, `indic_log_warn`, `indic_log_error`, or
`indic_log_ok` while a spinner or progress bar is active automatically clears
the active line, prints the log message, and re-renders the bar underneath:

```text
Before:  Upload [█████░░░░░]  50%

indic_log_info("Retrying chunk 4");

After:   ℹ Retrying chunk 4
         Upload [█████░░░░░]  50%
```

In plain (non-ANSI) mode, they print `[info]`, `[warn]`, `[error]`, and `[ok]`.

#### Horizontal rules, key-value lists, and tables

All three respect `indic_term_width()` and `INDIC_FLAG_ASCII`:

```text
indic_hr("Summary");
── Summary ────────────────────────────────────────────────────────────────────

indic_kv(keys, values, 2);
Host : api.example.com
Port : 8443

indic_table(headers, rows, 2, 2);
Service │ Status
────────┼───────
auth    │ ok
billing │ warn
```

### 6. Interactive prompts

- `indic_confirm("Continue?", default_yes)` prints `[Y/n]` or `[y/N]` and
  returns `1` (yes), `0` (no), or `-1` (EOF).
- `indic_prompt_secret("Password: ", buf, sizeof buf)` cleanly disables
  terminal echo (`termios` on POSIX, `SetConsoleMode` on Windows) while reading:

```text
Continue? [Y/n] y
Password:           ◀── typed characters hidden; echo restored on Enter
```

### 7. Multi-line progress (`indic_multi`) and contexts

`indic_multi` manages multiple concurrent progress bars and spinners on one
terminal. When a slot finishes, its completion line scrolls above the active
region while remaining slots continue updating in place:

```text
Step 1:                           Step 2 (slot 1 finishes):
[█████░░░░░]  50% core.tar.gz     ✔ core.tar.gz
⠋ verifying checksum              [█████████░]  90% assets.zip
                                  ⠙ verifying checksum
```

Use `indic_context_create(stream)` when different components need independent
output streams, flags, or timers; all terminal writes are serialized safely
across threads.

### 8. C++ RAII wrappers

When compiled as C++ (unless `INDIC_NO_CPP_WRAPPERS` is defined), `namespace indic`
provides non-copyable RAII guards that clean up automatically on scope exit
(including early returns and exceptions):

```cpp
{
    indic::Context ctx(stdout);
    indic::CursorGuard cursor(ctx);          // hides now, shows on scope exit
    indic::Spinner spin(ctx, "Complete");    // calls done("Complete") on scope exit
    spin.tick("Working...");
} // <-- cursor restored, spinner finished, context destroyed
```

Also includes `indic::ProgressBar` (`update()`, `bytes()`, auto-reset on scope
exit).

---

## Documentation

- **[User Guide](docs/USER_GUIDE.md)** — complete API reference, walkthroughs,
  contexts, threading, platform notes, and troubleshooting.
- [Examples](examples/) — standalone C programs for each feature.

## Options

Compile-time macros select defaults. Define them before including `indic.h` in
the translation unit that owns `INDIC_IMPLEMENTATION`. When using the
precompiled `indic::indic` CMake target, use the runtime flags instead.

### Compile-time macros

| Macro | Effect |
| --- | --- |
| `INDIC_IMPLEMENTATION` | Compile the implementation in this translation unit. Define it in exactly one `.c`/`.cpp` file. |
| `INDIC_ASCII` | Use `#` and `-` instead of Unicode block/box/spinner glyphs. |
| `INDIC_FORCE_TTY` | Assume the output accepts ANSI controls, bypassing `isatty()` and `TERM=dumb`. |
| `INDIC_FORCE_COLOR` | Emit SGR styles even without ANSI terminal controls. |
| `INDIC_NO_CPP_WRAPPERS` | Disable the `namespace indic` C++ RAII wrappers when compiling as C++. |

### Runtime flags

Set flags with `indic_set_flags(flags)` before `indic_init()`, or with
`indic_context_set_flags(context, flags)` before `indic_context_init()`.

| Flag | Effect |
| --- | --- |
| `INDIC_FLAG_NONE` | No forced behavior; use automatic detection. |
| `INDIC_FLAG_ASCII` | Use `#` and `-` for progress bars and ASCII fallbacks for spinners/layout. |
| `INDIC_FLAG_FORCE_TTY` | Treat the output as ANSI-capable. |
| `INDIC_FLAG_FORCE_COLOR` | Emit styles even without ANSI controls. |
| `INDIC_FLAG_DEFAULT` | Use the flags implied by the compile-time macros in the including translation unit. |

Setting flags replaces the current set, so combine `INDIC_FLAG_DEFAULT` with
extra flags to preserve compile-time choices. Both setters return `-1` once the
context is initialized.

### Environment variables

| Variable | Effect |
| --- | --- |
| `NO_COLOR` | Disables SGR styles. It does not disable progress redraws, spinner animation, or cursor control. |
| `TERM=dumb` | Disables ANSI controls unless forced with `INDIC_FORCE_TTY` or `INDIC_FLAG_FORCE_TTY`. |
| `COLUMNS` | Fallback terminal width when the operating system cannot report it. |

## License

MIT. See [LICENSE](LICENSE).
