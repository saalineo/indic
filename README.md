# indic.h

indic is a single-header C/C++ library for adding terminal feedback to
command-line tools: colors and styles, progress bars, spinners, cursor control,
and terminal-width reporting. It depends only on the C standard library and
platform terminal headers.

The goal is to make long-running command-line work look responsive without
pulling in a dependency or hand-writing ANSI escape sequences. Add `indic.h`
to a project, initialize once, and use the same plain C API from C or C++.
It supports Linux, macOS, and Windows; `indic_init()` enables ANSI support on
Windows consoles when possible.

## What it can do

- **Colors and styles** — foreground and background colors, bold, dim,
  italic, underline, reverse, 256-color and 24-bit RGB helpers, and
  `indic_printf()`/`indic_eprintf()`, with automatic disabling when output is
  redirected or `NO_COLOR` is set.
- **Simple progress bars** — fixed or terminal-fitted bars with 8x smoother
  fractional sub-character blocks (`▏▎▍▌▋▊▉█`), plus a clean plain-text
  fallback for logs.
- **Rich & byte-rate progress updates** — labels, elapsed time, ETA,
  indeterminate activity bars, narrow-terminal trimming, and
  `indic_progress_bytes()` with human-readable units (`MB/s`, `KB/s`) and
  EMA-smoothed speed/ETA.
- **Spinners and cursor control** — preset styles (line, Braille dots, dots,
  pulse, bouncing) and custom frame arrays, auto-throttled redraws, `done`/
  `fail`/`warn` completion states, and cursor hiding with automatic cleanup.
- **Status logging & layout primitives** — `indic_log_info`/`warn`/`error`/
  `ok` (automatically clearing and re-rendering active spinner or progress
  lines), horizontal rules (`indic_hr`), aligned key-value output (`indic_kv`),
  and terminal-fitted tables (`indic_table`).
- **Interactive prompts** — `indic_confirm` and `indic_prompt_secret` with
  clean terminal echo disabling (`termios` / `SetConsoleMode`).
- **Contexts and streams** — independent output streams and progress/spinner
  state per component, with serialized terminal writes for safe concurrent use.
- **Multi-line progress manager** — `indic_multi` stacks concurrent progress
  bars and spinners as live lines on one terminal, scrolling completed items
  above the active region.
- **Terminal awareness** — `isatty()`/`TERM` detection, `COLUMNS` fallback,
  and monotonic timing for elapsed time and ETA.
- **Flexible integration** — header-only single-file use or a precompiled
  CMake target, with compile-time and runtime configuration.
- **ASCII fallback** — `#` and `-` glyphs for terminals or fonts without
  Unicode block characters.

## Documentation

- **[User Guide](docs/USER_GUIDE.md)** — integration, quick start, complete API
  examples, configuration, contexts, threading, platform notes, and
  troubleshooting.
- [Examples](examples/) — standalone programs for each public feature.

All code examples and walkthroughs live in the User Guide.

## Options

Compile-time macros select defaults. Define them before including `indic.h` in
the translation unit that owns `INDIC_IMPLEMENTATION`. When using the
precompiled `indic::indic` CMake target, use the runtime flags instead.

### Compile-time macros

| Macro | Effect |
| --- | --- |
| `INDIC_IMPLEMENTATION` | Compile the implementation in this translation unit. Define it in exactly one `.c`/`.cpp` file. |
| `INDIC_ASCII` | Use `#` and `-` instead of Unicode block glyphs. |
| `INDIC_FORCE_TTY` | Assume the output accepts ANSI controls, bypassing `isatty()` and `TERM=dumb`. |
| `INDIC_FORCE_COLOR` | Emit SGR styles even without ANSI terminal controls. |

### Runtime flags

Set flags with `indic_set_flags(flags)` before `indic_init()`, or with
`indic_context_set_flags(context, flags)` before `indic_context_init()`.

| Flag | Effect |
| --- | --- |
| `INDIC_FLAG_NONE` | No forced behavior; use automatic detection. |
| `INDIC_FLAG_ASCII` | Use `#` and `-` for progress bars. |
| `INDIC_FLAG_FORCE_TTY` | Treat the output as ANSI-capable. |
| `INDIC_FLAG_FORCE_COLOR` | Emit styles even without ANSI controls. |
| `INDIC_FLAG_DEFAULT` | Use the flags implied by the compile-time macros in the including translation unit. |

Setting flags replaces the current set, so combine
`INDIC_FLAG_DEFAULT` with extra flags to preserve compile-time choices. Both
setters return `-1` once the context is initialized.

### Environment variables

| Variable | Effect |
| --- | --- |
| `NO_COLOR` | Disables SGR styles. It does not disable progress redraws, spinner animation, or cursor control. |
| `TERM=dumb` | Disables ANSI controls unless forced with `INDIC_FORCE_TTY` or `INDIC_FLAG_FORCE_TTY`. |
| `COLUMNS` | Fallback terminal width when the operating system cannot report it. |

## License

MIT. See [LICENSE](LICENSE).
