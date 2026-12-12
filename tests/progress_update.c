#define INDIC_FORCE_TTY
#define INDIC_IMPLEMENTATION
#include "../indic.h"
#include <assert.h>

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

    assert(unsetenv("COLUMNS") == 0);
    return 0;
}
