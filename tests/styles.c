#define INDIC_IMPLEMENTATION
#include "../indic.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void read_tmp(FILE *f, char *buf, size_t size) {
    size_t n;
    fflush(f);
    rewind(f);
    n = fread(buf, 1, size - 1, f);
    buf[n] = '\0';
}

static void test_sgr_macros_and_rgb(void) {
    FILE *out = tmpfile();
    indic_context *ctx;
    char sbuf[32];
    char combined[128];

    assert(out != NULL);
    unsetenv("NO_COLOR");
    ctx = indic_context_create(out);
    assert(ctx != NULL);
    assert(indic_context_set_flags(ctx, INDIC_FLAG_FORCE_COLOR) == 0);
    assert(indic_context_init(ctx) == 0);

    assert(strcmp(indic_context_style(ctx, INDIC_ITALIC), "\033[3m") == 0);
    assert(strcmp(indic_context_style(ctx, INDIC_UNDERLINE), "\033[4m") == 0);
    assert(strcmp(indic_context_style(ctx, INDIC_REVERSE), "\033[7m") == 0);
    assert(strcmp(indic_context_style(ctx, INDIC_BG_RED), "\033[41m") == 0);
    assert(strcmp(indic_context_style(ctx, INDIC_BG_CYAN), "\033[46m") == 0);

    /* Clamping and simultaneous ring-buffer calls in one expression */
    snprintf(combined, sizeof combined, "%s%s%s%s",
             indic_context_rgb(ctx, -5, 128, 300),
             indic_context_bg_rgb(ctx, 10, 20, 30),
             indic_context_color256(ctx, 202),
             indic_context_bg_color256(ctx, 999));
    assert(strcmp(combined,
                  "\033[38;2;0;128;255m"
                  "\033[48;2;10;20;30m"
                  "\033[38;5;202m"
                  "\033[48;5;255m") == 0);

    assert(indic_context_rgb_str(ctx, sbuf, sizeof sbuf, 1, 2, 3) == 0);
    assert(strcmp(sbuf, "\033[38;2;1;2;3m") == 0);
    assert(indic_context_bg_rgb_str(ctx, sbuf, sizeof sbuf, 4, 5, 6) == 0);
    assert(strcmp(sbuf, "\033[48;2;4;5;6m") == 0);
    assert(indic_context_color256_str(ctx, sbuf, sizeof sbuf, 42) == 0);
    assert(strcmp(sbuf, "\033[38;5;42m") == 0);
    assert(indic_context_bg_color256_str(ctx, sbuf, sizeof sbuf, 99) == 0);
    assert(strcmp(sbuf, "\033[48;5;99m") == 0);
    /* Too-small buffer fails cleanly */
    assert(indic_context_rgb_str(ctx, sbuf, 4, 1, 2, 3) == -1);

    indic_context_destroy(ctx);
    fclose(out);
}

static void test_no_color_disables_rgb(void) {
    FILE *out = tmpfile();
    indic_context *ctx;
    char sbuf[32] = "dirty";

    assert(out != NULL);
    setenv("NO_COLOR", "1", 1);
    ctx = indic_context_create(out);
    assert(ctx != NULL);
    assert(indic_context_set_flags(ctx, INDIC_FLAG_FORCE_TTY | INDIC_FLAG_FORCE_COLOR) == 0);
    assert(indic_context_init(ctx) == 1);

    assert(strcmp(indic_context_rgb(ctx, 255, 0, 0), "") == 0);
    assert(strcmp(indic_context_bg_rgb(ctx, 0, 255, 0), "") == 0);
    assert(strcmp(indic_context_color256(ctx, 196), "") == 0);
    assert(strcmp(indic_context_bg_color256(ctx, 21), "") == 0);
    assert(indic_context_rgb_str(ctx, sbuf, sizeof sbuf, 255, 0, 0) == 0);
    assert(strcmp(sbuf, "") == 0);

    indic_context_destroy(ctx);
    fclose(out);
    unsetenv("NO_COLOR");
}

static void test_context_printf(void) {
    FILE *out = tmpfile();
    indic_context *ctx;
    char buf[1024];
    char long_msg[400];
    int n;

    assert(out != NULL);
    unsetenv("NO_COLOR");
    ctx = indic_context_create(out);
    assert(ctx != NULL);
    assert(indic_context_set_flags(ctx, INDIC_FLAG_FORCE_COLOR) == 0);
    assert(indic_context_init(ctx) == 0);

    n = indic_context_printf(ctx, INDIC_RED, "err %d: %s\n", 42, "failed");
    assert(n == (int)strlen("err 42: failed\n"));

    /* NULL style prints without SGR */
    indic_context_printf(ctx, NULL, "plain %s\n", "ok");

    /* Long message > INDIC__STACK_LINE exercises heap fallback */
    memset(long_msg, 'x', sizeof long_msg - 1);
    long_msg[sizeof long_msg - 1] = '\0';
    n = indic_context_printf(ctx, INDIC_UNDERLINE, "%s", long_msg);
    assert(n == (int)(sizeof long_msg - 1));

    read_tmp(out, buf, sizeof buf);
    assert(strstr(buf, "\033[31merr 42: failed\n\033[0m") != NULL);
    assert(strstr(buf, "plain ok\n") != NULL);
    assert(strstr(buf, "\033[4mxxx") != NULL);

    indic_context_destroy(ctx);
    fclose(out);
}

static void test_default_printf_and_no_color(void) {
    FILE *out = tmpfile();
    char buf[256];

    assert(out != NULL);
    setenv("NO_COLOR", "1", 1);
    assert(indic_set_output(out) == 0);
    assert(indic_set_flags(INDIC_FLAG_FORCE_COLOR) == 0);
    assert(indic_init() == 0);

    assert(strcmp(indic_rgb(10, 20, 30), "") == 0);
    assert(indic_printf(INDIC_BOLD, "hello %s\n", "world") == 12);
    read_tmp(out, buf, sizeof buf);
    assert(strcmp(buf, "hello world\n") == 0);

    fclose(out);
    unsetenv("NO_COLOR");
}

int main(void) {
    test_sgr_macros_and_rgb();
    test_no_color_disables_rgb();
    test_context_printf();
    test_default_printf_and_no_color();
    printf("style tests passed\n");
    return 0;
}
