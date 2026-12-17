#define INDIC_IMPLEMENTATION
#include "../indic.h"

#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct multi_worker_args {
    indic_multi *multi;
    indic_multi_slot slot;
    const char *label;
} multi_worker_args;

static void *run_worker(void *opaque) {
    multi_worker_args *args = (multi_worker_args *)opaque;
    int i;
    for (i = 0; i <= 10; i++) {
        indic_multi_progress_update(args->multi, args->slot, args->label,
                                    (double)i / 10.0);
    }
    return NULL;
}

static void read_tmp(FILE *f, char *buf, size_t size) {
    size_t n;
    fflush(f);
    rewind(f);
    n = fread(buf, 1, size - 1, f);
    buf[n] = '\0';
}

static void test_ansi_multi(void) {
    FILE *out = tmpfile();
    indic_context *ctx;
    indic_multi *multi;
    indic_multi_slot s0, s1, s2;
    indic_progress_options opts = { 10, 0, 0 };
    char buf[16384];

    assert(out != NULL);
    ctx = indic_context_create(out);
    assert(ctx != NULL);
    assert(indic_context_set_flags(ctx, INDIC_FLAG_FORCE_TTY | INDIC_FLAG_ASCII) == 0);
    assert(indic_context_init(ctx) == 1);

    multi = indic_multi_create(ctx);
    assert(multi != NULL);

    s0 = indic_multi_add(multi, "starting");
    s1 = indic_multi_add(multi, "waiting");
    s2 = indic_multi_add(multi, "spin");
    assert(s0 >= 0 && s1 > s0 && s2 > s1);

    indic_multi_progress_update_ex(multi, s0, "dl-a", 0.5, &opts);
    indic_multi_spinner_tick(multi, s2, "checking");
    indic_multi_println(multi, "log: milestone");
    indic_multi_progress_update_ex(multi, s0, "dl-a", 1.0, &opts);
    indic_multi_spinner_done(multi, s2, "checked");
    assert(indic_multi_remove(multi, s1) == 0);
    assert(indic_multi_remove(multi, s1) == -1);
    assert(indic_multi_remove(multi, INDIC_MULTI_INVALID_SLOT) == -1);

    indic_multi_destroy(multi);

    read_tmp(out, buf, sizeof buf);
    assert(strstr(buf, "\033[1A\r\033[J") != NULL);
    assert(strstr(buf, "\033[2A\r\033[J") != NULL);
    assert(strstr(buf, "\033[3A\r\033[J") != NULL);
    assert(strstr(buf, "dl-a [#####-----]  50%") != NULL);
    assert(strstr(buf, "| checking") != NULL);
    assert(strstr(buf, "log: milestone\n") != NULL);
    assert(strstr(buf, "dl-a [##########] 100%\n") != NULL);
    assert(strstr(buf, INDIC_GREEN "\xE2\x9C\x94" INDIC_RESET " checked\n") != NULL ||
           strstr(buf, "\xE2\x9C\x94 checked\n") != NULL);

    indic_context_destroy(ctx);
    fclose(out);
}

static void test_non_tty_fallback(void) {
    FILE *out = tmpfile();
    indic_context *ctx;
    indic_multi *multi;
    indic_multi_slot s0, s1;
    indic_progress_options opts = { 10, 0, 0 };
    char buf[4096];

    assert(out != NULL);
    ctx = indic_context_create(out);
    assert(ctx != NULL);
    assert(indic_context_set_flags(ctx, INDIC_FLAG_ASCII) == 0);
    assert(indic_context_init(ctx) == 0);

    multi = indic_multi_create(ctx);
    assert(multi != NULL);

    s0 = indic_multi_add(multi, "init");
    s1 = indic_multi_add(multi, "spin");
    indic_multi_progress_update_ex(multi, s0, "job", 0.5, &opts);
    indic_multi_spinner_tick(multi, s1, "working");
    indic_multi_println(multi, "note: plain");
    indic_multi_progress_update_ex(multi, s0, "job", 1.0, &opts);
    indic_multi_spinner_done(multi, s1, "finished");

    indic_multi_destroy(multi);

    read_tmp(out, buf, sizeof buf);
    assert(strstr(buf, "\033[") == NULL);
    assert(strstr(buf, "50%") == NULL);
    assert(strstr(buf, "note: plain\n") != NULL);
    assert(strstr(buf, "job [##########] 100%\n") != NULL);
    assert(strstr(buf, "done: finished\n") != NULL);

    indic_context_destroy(ctx);
    fclose(out);
}

static void test_narrow_terminal_clamping(void) {
    FILE *out = tmpfile();
    indic_context *ctx;
    indic_multi *multi;
    indic_multi_slot s0;
    char buf[4096];
    char *line, *nl;

    assert(out != NULL);
    setenv("COLUMNS", "20", 1);

    ctx = indic_context_create(out);
    assert(ctx != NULL);
    assert(indic_context_set_flags(ctx, INDIC_FLAG_FORCE_TTY | INDIC_FLAG_ASCII) == 0);
    assert(indic_context_init(ctx) == 1);

    multi = indic_multi_create(ctx);
    assert(multi != NULL);

    s0 = indic_multi_add(multi, "this_initial_line_is_far_too_long_for_20_cols");
    indic_multi_spinner_tick(multi, s0, "a_very_long_spinner_message_that_must_clamp");
    indic_multi_destroy(multi);

    read_tmp(out, buf, sizeof buf);
    line = strstr(buf, "| ");
    assert(line != NULL);
    nl = strchr(line, '\n');
    assert(nl != NULL);
    assert((size_t)(nl - line) <= 19);

    indic_context_destroy(ctx);
    fclose(out);
    unsetenv("COLUMNS");
}

static void test_concurrent_workers(void) {
    FILE *out = tmpfile();
    indic_context *ctx;
    indic_multi *multi;
    pthread_t threads[4];
    multi_worker_args args[4];
    const char *labels[4] = { "w0", "w1", "w2", "w3" };
    char buf[32768];
    int i;

    assert(out != NULL);
    ctx = indic_context_create(out);
    assert(ctx != NULL);
    assert(indic_context_set_flags(ctx, INDIC_FLAG_FORCE_TTY | INDIC_FLAG_ASCII) == 0);
    assert(indic_context_init(ctx) == 1);

    multi = indic_multi_create(ctx);
    assert(multi != NULL);

    for (i = 0; i < 4; i++) {
        args[i].multi = multi;
        args[i].label = labels[i];
        args[i].slot = indic_multi_add(multi, labels[i]);
        assert(args[i].slot >= 0);
    }
    for (i = 0; i < 4; i++)
        assert(pthread_create(&threads[i], NULL, run_worker, &args[i]) == 0);
    for (i = 0; i < 4; i++)
        assert(pthread_join(threads[i], NULL) == 0);

    indic_multi_destroy(multi);
    read_tmp(out, buf, sizeof buf);
    for (i = 0; i < 4; i++)
        assert(strstr(buf, labels[i]) != NULL);

    indic_context_destroy(ctx);
    fclose(out);
}

int main(void) {
    test_ansi_multi();
    test_non_tty_fallback();
    test_narrow_terminal_clamping();
    test_concurrent_workers();
    printf("multi tests passed\n");
    return 0;
}
