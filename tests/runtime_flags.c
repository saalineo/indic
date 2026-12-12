#define INDIC_IMPLEMENTATION
#include "../indic.h"
#include <assert.h>

static FILE *open_stream(void) {
    FILE *stream = tmpfile();
    assert(stream != NULL);
    return stream;
}

static void read_stream(FILE *stream, char *buf, size_t size) {
    size_t n;
    fflush(stream);
    rewind(stream);
    n = fread(buf, 1, size - 1, stream);
    buf[n] = '\0';
}

static void test_global_flags(void) {
    char buf[64];

    assert(indic_get_flags() == INDIC_FLAG_DEFAULT);
    assert(indic_set_flags(INDIC_FLAG_ASCII) == 0);
    assert(indic_get_flags() == INDIC_FLAG_ASCII);

    assert(indic_progress_str_size(4) == 12);
    assert(indic_progress_str(buf, sizeof buf, 0.5, 4) == 0);
    assert(strcmp(buf, "[##--]  50%") == 0);

    assert(indic_set_flags(INDIC_FLAG_NONE) == 0);
    assert(indic_progress_str_size(4) == 20);
    assert(indic_set_flags(INDIC_FLAG_ASCII) == 0);
}

static void test_ascii_force_tty_context(void) {
    indic_context *context;
    FILE *stream = open_stream();
    char buf[2048];

    assert(setenv("TERM", "dumb", 1) == 0);
    assert(setenv("NO_COLOR", "1", 1) == 0);

    context = indic_context_create(stream);
    assert(context != NULL);
    assert(indic_context_get_flags(context) == INDIC_FLAG_DEFAULT);
    assert(indic_context_set_flags(
               context, INDIC_FLAG_ASCII | INDIC_FLAG_FORCE_TTY) == 0);
    assert(indic_context_get_flags(context) ==
           (INDIC_FLAG_ASCII | INDIC_FLAG_FORCE_TTY));
    assert(indic_context_init(context) == 1);

    /* NO_COLOR disables styles even when ANSI controls are forced. */
    assert(strcmp(indic_context_style(context, INDIC_GREEN), "") == 0);

    /* Flags are fixed once the terminal configuration is initialized. */
    assert(indic_context_set_flags(context, INDIC_FLAG_ASCII) == -1);

    indic_context_progress(context, 0.5, 4);
    indic_context_progress_update_ex(context, "Job", 0.5, NULL);
    indic_context_progress_update(context, "Waiting",
                                  INDIC_PROGRESS_INDETERMINATE);
    read_stream(stream, buf, sizeof buf);
    assert(strstr(buf, "[##--]  50%") != NULL);
    assert(strstr(buf, "Job [") != NULL);
    assert(strstr(buf, "Waiting [") != NULL);
    assert(strstr(buf, "\xE2\x96\x88") == NULL);
    assert(strstr(buf, "\xE2\x96\x91") == NULL);

    indic_context_destroy(context);
    fclose(stream);
}

static void test_force_color_context(void) {
    indic_context *context;
    FILE *stream = open_stream();

    assert(setenv("TERM", "dumb", 1) == 0);
    assert(unsetenv("NO_COLOR") == 0);

    context = indic_context_create(stream);
    assert(context != NULL);
    assert(indic_context_set_flags(context, INDIC_FLAG_FORCE_COLOR) == 0);
    assert(indic_context_init(context) == 0);
    assert(strcmp(indic_context_style(context, INDIC_RED), INDIC_RED) == 0);

    indic_context_destroy(context);
    fclose(stream);
}

static void test_default_context_flags(void) {
    FILE *stream = open_stream();
    char buf[1024];

    assert(setenv("TERM", "dumb", 1) == 0);
    assert(setenv("NO_COLOR", "1", 1) == 0);
    assert(indic_set_output(stream) == 0);
    assert(indic_set_flags(INDIC_FLAG_ASCII | INDIC_FLAG_FORCE_TTY) == 0);
    assert(indic_init() == 1);
    assert(indic_set_flags(INDIC_FLAG_ASCII) == -1);

    indic_spinner_tick("global");
    indic_spinner_done("complete");
    read_stream(stream, buf, sizeof buf);
    assert(strstr(buf, "\033[K| global") != NULL);
    assert(strstr(buf, "complete") != NULL);
    assert(strstr(buf, "\033[32m") == NULL);
}

int main(void) {
    assert(indic_context_set_flags(NULL, INDIC_FLAG_ASCII) == -1);
    assert(indic_context_get_flags(NULL) == INDIC_FLAG_NONE);

    test_global_flags();
    test_ascii_force_tty_context();
    test_force_color_context();
    test_default_context_flags();

    puts("runtime flags test passed");
    return 0;
}
