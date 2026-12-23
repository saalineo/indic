#define _POSIX_C_SOURCE 200809L
#define INDIC_FORCE_TTY
#define INDIC_IMPLEMENTATION
#include "../indic.h"
#include <assert.h>
#include <time.h>

static void sleep_ms(long ms) {
    struct timespec ts;
    ts.tv_sec = ms / 1000;
    ts.tv_nsec = (ms % 1000) * 1000000L;
    nanosleep(&ts, NULL);
}

static size_t count_display_cols(const char *line) {
    size_t cols = 0;
    const unsigned char *p = (const unsigned char *)line;
    while (*p) {
        if ((*p & 0xC0) != 0x80) cols++;
        p++;
    }
    return cols;
}

static int is_valid_utf8(const char *s) {
    const unsigned char *p = (const unsigned char *)s;
    while (*p) {
        if (*p < 0x80) {
            p++;
        } else if ((*p & 0xE0) == 0xC0) {
            if ((p[1] & 0xC0) != 0x80) return 0;
            p += 2;
        } else if ((*p & 0xF0) == 0xE0) {
            if ((p[1] & 0xC0) != 0x80 || (p[2] & 0xC0) != 0x80) return 0;
            p += 3;
        } else if ((*p & 0xF8) == 0xF0) {
            if ((p[1] & 0xC0) != 0x80 || (p[2] & 0xC0) != 0x80 ||
                (p[3] & 0xC0) != 0x80)
                return 0;
            p += 4;
        } else {
            return 0;
        }
    }
    return 1;
}

static const char *strip_ansi_prefix(const char *s) {
    if (strncmp(s, "\r\033[K", 4) == 0) return s + 4;
    return s;
}

static void capture_single_update(const char *label, double fraction,
                                  const indic_progress_options *options,
                                  char *out, size_t out_size) {
    FILE *stream = tmpfile();
    indic_context *ctx;
    size_t n;
    assert(stream != NULL);
    ctx = indic_context_create(stream);
    assert(ctx != NULL);
    assert(indic_context_init(ctx) == 1);

    indic_context_progress_update_ex(ctx, label, fraction, options);
    fflush(stream);
    rewind(stream);
    n = fread(out, 1, out_size - 1, stream);
    out[n] = '\0';
    if (n > 0 && out[n - 1] == '\n') out[n - 1] = '\0';

    indic_context_destroy(ctx);
    fclose(stream);
}

int main(void) {
    FILE *output = tmpfile();
    char text[4096] = { 0 };
    char line_buf[1024] = { 0 };
    char duration[16];
    const char *rendered;
    indic_progress_options options = INDIC_PROGRESS_OPTIONS_INIT;

    assert(unsetenv("COLUMNS") == 0);
    assert(output != NULL);
    assert(indic_set_output(output) == 0);
    assert(indic_init() == 1);

    indic__format_duration(duration, sizeof duration, 1.0);
    assert(strcmp(duration, "00:00:01") == 0);

    indic_progress_update("Downloading", 0.5);
    indic_progress_update("Waiting", INDIC_PROGRESS_INDETERMINATE);
    options.width = 4;
    options.show_eta = 0;
    indic_progress_update_ex("Finishing", 1.0, &options);

    rewind(output);
    assert(fread(text, 1, sizeof text - 1, output) > 0);
    assert(strstr(text, "Downloading") != NULL);
    assert(strstr(text, " 50%") != NULL);
    assert(strstr(text, "elapsed") != NULL);
    assert(strstr(text, "eta") != NULL);
    assert(strstr(text, "Waiting") != NULL);
    assert(strstr(text, "Finishing") != NULL);
    assert(strstr(strstr(text, "Finishing"), "eta") == NULL);

    /* Long ASCII label is truncated with "..." to fit 80-column terminal. */
    {
        const char *long_label =
            "Synchronizing a very long repository path that exceeds eighty "
            "terminal columns by a wide margin";
        capture_single_update(long_label, 0.5, NULL, line_buf, sizeof line_buf);
        rendered = strip_ansi_prefix(line_buf);
        assert(count_display_cols(rendered) <= 79);
        assert(strstr(rendered, "... [") != NULL);
        assert(strstr(rendered, " 50%") != NULL);
        assert(strstr(rendered, "elapsed") != NULL);
        assert(strstr(rendered, "eta") != NULL);
    }

    /* Long UTF-8 label truncates on codepoint boundaries without split bytes. */
    {
        const char *utf8_label =
            "\xCE\xB1\xCE\xB2\xCE\xB3\xCE\xB4\xCE\xB5"
            "\xCE\xB1\xCE\xB2\xCE\xB3\xCE\xB4\xCE\xB5"
            "\xCE\xB1\xCE\xB2\xCE\xB3\xCE\xB4\xCE\xB5"
            "\xCE\xB1\xCE\xB2\xCE\xB3\xCE\xB4\xCE\xB5"
            "\xCE\xB1\xCE\xB2\xCE\xB3\xCE\xB4\xCE\xB5"
            "\xCE\xB1\xCE\xB2\xCE\xB3\xCE\xB4\xCE\xB5";
        capture_single_update(utf8_label, 0.25, NULL, line_buf, sizeof line_buf);
        rendered = strip_ansi_prefix(line_buf);
        assert(is_valid_utf8(rendered));
        assert(count_display_cols(rendered) <= 79);
        assert(strstr(rendered, "... [") != NULL);
    }

    /* Control characters in labels are sanitized so they cannot break lines. */
    capture_single_update("Step\nOne\rTwo\tThree", 0.5, NULL,
                          line_buf, sizeof line_buf);
    rendered = strip_ansi_prefix(line_buf);
    assert(strchr(rendered, '\n') == NULL);
    assert(strchr(rendered, '\r') == NULL);
    assert(strchr(rendered, '\t') == NULL);
    assert(strstr(rendered, "Step One Two Three") != NULL);

    /* Explicit width still keeps the full line within the terminal width. */
    {
        indic_progress_options custom = INDIC_PROGRESS_OPTIONS_INIT;
        custom.width = 24;
        capture_single_update("A moderately long label for custom bar width",
                              0.5, &custom, line_buf, sizeof line_buf);
        rendered = strip_ansi_prefix(line_buf);
        assert(count_display_cols(rendered) <= 79);
        assert(strstr(rendered, "... [") != NULL);
    }

    /* Narrow terminal (36 cols) drops ETA first while keeping elapsed & bar. */
    assert(setenv("COLUMNS", "36", 1) == 0);
    capture_single_update("Building", 0.5, NULL, line_buf, sizeof line_buf);
    rendered = strip_ansi_prefix(line_buf);
    assert(count_display_cols(rendered) <= 35);
    assert(strstr(rendered, "elapsed") != NULL);
    assert(strstr(rendered, "eta") == NULL);

    /* Very narrow terminal (20 cols) drops details so the bar still fits. */
    assert(setenv("COLUMNS", "20", 1) == 0);
    capture_single_update("Building", 0.5, NULL, line_buf, sizeof line_buf);
    rendered = strip_ansi_prefix(line_buf);
    assert(count_display_cols(rendered) <= 19);
    assert(strstr(rendered, " 50%") != NULL);
    assert(strstr(rendered, "elapsed") == NULL);

    /* Simple progress bar also clamps to narrow terminals. */
    {
        FILE *stream = tmpfile();
        indic_context *ctx;
        size_t n;
        assert(setenv("COLUMNS", "15", 1) == 0);
        assert(stream != NULL);
        ctx = indic_context_create(stream);
        assert(ctx != NULL);
        assert(indic_context_init(ctx) == 1);
        indic_context_progress(ctx, 0.5, 40);
        fflush(stream);
        rewind(stream);
        n = fread(line_buf, 1, sizeof line_buf - 1, stream);
        line_buf[n] = '\0';
        rendered = strip_ansi_prefix(line_buf);
        assert(count_display_cols(rendered) <= 14);
        assert(strstr(rendered, " 50%") != NULL);
        indic_context_destroy(ctx);
        fclose(stream);
    }

    /* Wide explicit widths use the heap fallback without losing data. */
    {
        FILE *stream = tmpfile();
        indic_context *ctx;
        char wide[4096];
        size_t n;

        assert(setenv("COLUMNS", "2000", 1) == 0);
        assert(stream != NULL);
        ctx = indic_context_create(stream);
        assert(ctx != NULL);
        assert(indic_context_init(ctx) == 1);

        options.width = 500;
        options.show_eta = 0;
        indic_context_progress(ctx, 0.5, 500);
        indic_context_progress_update_ex(ctx, "Wide", 0.5, &options);

        fflush(stream);
        rewind(stream);
        n = fread(wide, 1, sizeof wide - 1, stream);
        wide[n] = '\0';
        assert(strlen(wide) > 2000);
        assert(strstr(wide, "Wide [") != NULL);
        assert(strstr(wide, " 50%") != NULL);

        indic_context_destroy(ctx);
        fclose(stream);
    }

    /* Fractional sub-character blocks render 8 steps per cell when ASCII is off. */
    {
        char bar_buf[128];
        FILE *ascii_stream = tmpfile();
        indic_context *ascii_ctx;

        assert(indic_progress_str(bar_buf, sizeof bar_buf, 0.125, 1) == 0);
        assert(strcmp(bar_buf, "[\xE2\x96\x8F]  13%") == 0);
        assert(indic_progress_str(bar_buf, sizeof bar_buf, 0.5, 1) == 0);
        assert(strcmp(bar_buf, "[\xE2\x96\x8C]  50%") == 0);
        assert(indic_progress_str(bar_buf, sizeof bar_buf, 0.875, 1) == 0);
        assert(strcmp(bar_buf, "[\xE2\x96\x89]  88%") == 0);
        assert(indic_progress_str(bar_buf, sizeof bar_buf, 0.375, 4) == 0);
        assert(strcmp(bar_buf, "[\xE2\x96\x88\xE2\x96\x8C\xE2\x96\x91\xE2\x96\x91]  38%") == 0);

        assert(ascii_stream != NULL);
        ascii_ctx = indic_context_create(ascii_stream);
        assert(ascii_ctx != NULL);
        assert(indic_context_set_flags(ascii_ctx, INDIC_FLAG_FORCE_TTY | INDIC_FLAG_ASCII) == 0);
        assert(indic_context_init(ascii_ctx) == 1);
        indic_context_progress(ascii_ctx, 0.375, 4);
        fflush(ascii_stream);
        rewind(ascii_stream);
        assert(fread(line_buf, 1, sizeof line_buf - 1, ascii_stream) > 0);
        assert(strstr(line_buf, "[##--]  38%") != NULL);
        indic_context_destroy(ascii_ctx);
        fclose(ascii_stream);
    }

    /* Byte-rate progress with human-readable units and EMA speed/ETA. */
    {
        FILE *stream = tmpfile();
        indic_context *ctx;
        indic_progress_options byte_opts = { 10, 1, 1 };
        unsigned long long total = 80ULL * 1024ULL * 1024ULL;
        unsigned long long done1 = 14889779ULL; /* ~14.2 MB */
        unsigned long long done2 = 30ULL * 1024ULL * 1024ULL;
        char bbuf[4096] = { 0 };
        double ema_after_burst, ema_after_stall;
        size_t n;

        assert(unsetenv("COLUMNS") == 0);
        assert(stream != NULL);
        ctx = indic_context_create(stream);
        assert(ctx != NULL);
        assert(indic_context_init(ctx) == 1);

        indic_context_progress_bytes_ex(ctx, "Fetch", done1, total, &byte_opts);
        sleep_ms(30);
        indic_context_progress_bytes_ex(ctx, "Fetch", done2, total, &byte_opts);
        ema_after_burst = ctx->progress.ema_rate;
        assert(ctx->progress.has_ema == 1);
        assert(ema_after_burst > 0.0);

        /* Simulate a stall (0 bytes transferred over 60 ms) -> EMA rate drops. */
        sleep_ms(60);
        indic_context_progress_bytes_ex(ctx, "Fetch", done2, total, &byte_opts);
        ema_after_stall = ctx->progress.ema_rate;
        assert(ema_after_stall < ema_after_burst);

        /* Complete resets bar state and prints final newline. */
        indic_context_progress_bytes_ex(ctx, "Fetch", total, total, &byte_opts);
        assert(ctx->progress.active == 0);

        /* Unknown total_bytes == 0 renders indeterminate bar + byte count. */
        indic_context_progress_bytes_ex(ctx, "Stream", 2048ULL, 0ULL, &byte_opts);

        fflush(stream);
        rewind(stream);
        n = fread(bbuf, 1, sizeof bbuf - 1, stream);
        bbuf[n] = '\0';
        assert(strstr(bbuf, "14.2 MB / 80.0 MB") != NULL);
        assert(strstr(bbuf, "/s | eta ") != NULL);
        assert(strstr(bbuf, "80.0 MB / 80.0 MB") != NULL);
        assert(strstr(bbuf, "Stream [") != NULL);
        assert(strstr(bbuf, "2.0 KB") != NULL);

        indic_context_destroy(ctx);
        fclose(stream);
    }

    assert(unsetenv("COLUMNS") == 0);
    return 0;
}
