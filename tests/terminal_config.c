#define INDIC_IMPLEMENTATION
#include "../indic.h"
#include <assert.h>

int main(void) {
    assert(setenv("TERM", "dumb", 1) == 0);
    assert(unsetenv("NO_COLOR") == 0);

    assert(indic_init() == 0);
    assert(strcmp(indic_style(INDIC_RED), "") == 0);

    /* COLUMNS is the fallback when the stream has no terminal size. */
    {
        FILE *stream = tmpfile();
        indic_context *ctx;

        assert(stream != NULL);
        ctx = indic_context_create(stream);
        assert(ctx != NULL);

        assert(setenv("COLUMNS", " 72 ", 1) == 0);
        assert(indic_context_term_width(ctx) == 72);
        assert(indic_context_term_width(NULL) == 72);

        assert(setenv("COLUMNS", "wide", 1) == 0);
        assert(indic_context_term_width(ctx) == 80);
        assert(indic_context_term_width(NULL) == 80);

        assert(unsetenv("COLUMNS") == 0);
        assert(indic_context_term_width(NULL) == 80);

        indic_context_destroy(ctx);
        fclose(stream);
    }

    /* Non-ANSI mode preserves full labels on completion without truncation. */
    {
        FILE *stream = tmpfile();
        indic_context *ctx;
        char buf[512] = { 0 };
        const char *long_label =
            "Non-TTY completion label that is intentionally longer than eighty "
            "characters so log output stays complete";
        size_t n;

        assert(stream != NULL);
        ctx = indic_context_create(stream);
        assert(ctx != NULL);
        assert(indic_context_init(ctx) == 0);
        indic_context_progress_update(ctx, long_label, 1.0);
        fflush(stream);
        rewind(stream);
        n = fread(buf, 1, sizeof buf - 1, stream);
        buf[n] = '\0';
        assert(strstr(buf, long_label) != NULL);
        assert(strstr(buf, "100%") != NULL);
        indic_context_destroy(ctx);
        fclose(stream);
    }

    puts("terminal configuration test passed");
    return 0;
}
