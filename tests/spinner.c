#define _POSIX_C_SOURCE 200809L
#define INDIC_IMPLEMENTATION
#include "../indic.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static void sleep_ms(long ms) {
    struct timespec ts;
    ts.tv_sec = ms / 1000;
    ts.tv_nsec = (ms % 1000) * 1000000L;
    nanosleep(&ts, NULL);
}

static void read_tmp(FILE *f, char *buf, size_t size) {
    size_t n;
    fflush(f);
    rewind(f);
    n = fread(buf, 1, size - 1, f);
    buf[n] = '\0';
}

static size_t count_substr(const char *haystack, const char *needle) {
    size_t count = 0;
    size_t nlen = strlen(needle);
    const char *p = haystack;
    while ((p = strstr(p, needle)) != NULL) {
        count++;
        p += nlen;
    }
    return count;
}

static void test_preset_frames(void) {
    assert(strcmp(indic_spinner_frame_str(INDIC_SPINNER_LINE, 0), "|") == 0);
    assert(strcmp(indic_spinner_frame_str(INDIC_SPINNER_LINE, 1), "/") == 0);
    assert(strcmp(indic_spinner_frame_str(INDIC_SPINNER_LINE, 2), "-") == 0);
    assert(strcmp(indic_spinner_frame_str(INDIC_SPINNER_LINE, 3), "\\") == 0);
    assert(strcmp(indic_spinner_frame_str(INDIC_SPINNER_LINE, -1), "\\") == 0);

    assert(strcmp(indic_spinner_frame_str(INDIC_SPINNER_BRAILLE, 0), "\xE2\xA0\x8B") == 0);
    assert(strcmp(indic_spinner_frame_str(INDIC_SPINNER_BRAILLE, 9), "\xE2\xA0\x8F") == 0);
    assert(strcmp(indic_spinner_frame_str(INDIC_SPINNER_BRAILLE, 10), "\xE2\xA0\x8B") == 0);

    assert(strcmp(indic_spinner_frame_str(INDIC_SPINNER_DOTS, 0), ".  ") == 0);
    assert(strcmp(indic_spinner_frame_str(INDIC_SPINNER_DOTS, 2), "...") == 0);
    assert(strcmp(indic_spinner_frame_str(INDIC_SPINNER_DOTS, 3), "   ") == 0);

    assert(strcmp(indic_spinner_frame_str(INDIC_SPINNER_PULSE, 0), "\xE2\x96\x88") == 0);
    assert(strcmp(indic_spinner_frame_str(INDIC_SPINNER_PULSE, 3), "\xE2\x96\x91") == 0);

    assert(strcmp(indic_spinner_frame_str(INDIC_SPINNER_BOUNCING, 0), "[=   ]") == 0);
    assert(strcmp(indic_spinner_frame_str(INDIC_SPINNER_BOUNCING, 3), "[   =]") == 0);
}

static void test_custom_frames_and_styles(void) {
    FILE *out = tmpfile();
    indic_context *ctx;
    char buf[4096];

    assert(out != NULL);
    ctx = indic_context_create(out);
    assert(ctx != NULL);
    assert(indic_context_set_flags(ctx, INDIC_FLAG_FORCE_TTY) == 0);
    assert(indic_context_init(ctx) == 1);
    indic_context_spinner_set_fps(ctx, 0);

    assert(indic_context_spinner_set_style(ctx, INDIC_SPINNER_CUSTOM) == -1);
    assert(indic_context_spinner_set_frames(ctx, NULL, 2) == -1);
    {
        const char *empty_arr[1] = { NULL };
        assert(indic_context_spinner_set_frames(ctx, empty_arr, 0) == -1);
        assert(indic_context_spinner_set_frames(ctx, empty_arr, 1) == -1);
    }

    {
        char f0[8] = "A";
        char f1[8] = "B";
        const char *custom[2];
        custom[0] = f0;
        custom[1] = f1;
        assert(indic_context_spinner_set_frames(ctx, custom, 2) == 0);
        /* Mutate caller buffers to verify deep copy */
        strcpy(f0, "Z");
        strcpy(f1, "Z");
    }

    indic_context_spinner_tick(ctx, "step");
    indic_context_spinner_tick(ctx, "step");
    assert(indic_context_spinner_set_style(ctx, INDIC_SPINNER_DOTS) == 0);
    indic_context_spinner_tick(ctx, "dots");
    indic_context_spinner_tick(ctx, "dots");

    read_tmp(out, buf, sizeof buf);
    assert(strstr(buf, "\033[KA step") != NULL);
    assert(strstr(buf, "\033[KB step") != NULL);
    assert(strstr(buf, "\033[K.   dots") != NULL);
    assert(strstr(buf, "\033[K..  dots") != NULL);

    indic_context_destroy(ctx);
    fclose(out);
}

static void test_ascii_fallback_and_completion(void) {
    FILE *ansi_out = tmpfile();
    FILE *plain_out = tmpfile();
    indic_context *ansi_ctx;
    indic_context *plain_ctx;
    char buf[4096];

    assert(ansi_out != NULL && plain_out != NULL);

    ansi_ctx = indic_context_create(ansi_out);
    assert(ansi_ctx != NULL);
    assert(indic_context_set_flags(ansi_ctx, INDIC_FLAG_FORCE_TTY | INDIC_FLAG_FORCE_COLOR | INDIC_FLAG_ASCII) == 0);
    assert(indic_context_init(ansi_ctx) == 1);
    indic_context_spinner_set_fps(ansi_ctx, 0);

    assert(indic_context_spinner_set_style(ansi_ctx, INDIC_SPINNER_BRAILLE) == 0);
    indic_context_spinner_tick(ansi_ctx, "ascii");
    assert(indic_context_spinner_set_style(ansi_ctx, INDIC_SPINNER_PULSE) == 0);
    indic_context_spinner_tick(ansi_ctx, "pulse");
    indic_context_spinner_done(ansi_ctx, "ok");
    indic_context_spinner_fail(ansi_ctx, "bad");
    indic_context_spinner_warn(ansi_ctx, "careful");

    read_tmp(ansi_out, buf, sizeof buf);
    assert(strstr(buf, "\033[K| ascii") != NULL);
    assert(strstr(buf, "\033[K# pulse") != NULL);
    assert(strstr(buf, INDIC_GREEN "\xE2\x9C\x94" INDIC_RESET " ok\n") != NULL);
    assert(strstr(buf, INDIC_RED "\xE2\x9C\x98" INDIC_RESET " bad\n") != NULL);
    assert(strstr(buf, INDIC_YELLOW "!" INDIC_RESET " careful\n") != NULL);

    plain_ctx = indic_context_create(plain_out);
    assert(plain_ctx != NULL);
    assert(indic_context_set_flags(plain_ctx, INDIC_FLAG_NONE) == 0);
    assert(indic_context_init(plain_ctx) == 0);
    indic_context_spinner_done(plain_ctx, "ok");
    indic_context_spinner_fail(plain_ctx, "bad");
    indic_context_spinner_warn(plain_ctx, "careful");

    read_tmp(plain_out, buf, sizeof buf);
    assert(strstr(buf, "done: ok\n") != NULL);
    assert(strstr(buf, "fail: bad\n") != NULL);
    assert(strstr(buf, "warn: careful\n") != NULL);

    indic_context_destroy(ansi_ctx);
    indic_context_destroy(plain_ctx);
    fclose(ansi_out);
    fclose(plain_out);
}

static void test_auto_throttling(void) {
    FILE *out = tmpfile();
    indic_context *ctx;
    char buf[4096];
    int i;

    assert(out != NULL);
    ctx = indic_context_create(out);
    assert(ctx != NULL);
    assert(indic_context_set_flags(ctx, INDIC_FLAG_FORCE_TTY) == 0);
    assert(indic_context_init(ctx) == 1);

    /* Tight loop with default throttling (~20 FPS / 50 ms) should emit once */
    for (i = 0; i < 50; i++)
        indic_context_spinner_tick(ctx, "loop");

    read_tmp(out, buf, sizeof buf);
    assert(count_substr(buf, "loop") == 1);
    assert(strstr(buf, "\033[K| loop") != NULL);

    /* After waiting > 50 ms, next tick draws frame 1 ('/') */
    sleep_ms(65);
    indic_context_spinner_tick(ctx, "loop");
    read_tmp(out, buf, sizeof buf);
    assert(count_substr(buf, "loop") == 2);
    assert(strstr(buf, "\033[K/ loop") != NULL);

    /* Completion helper is never throttled and resets tick for next spinner */
    indic_context_spinner_fail(ctx, "stopped");
    indic_context_spinner_tick(ctx, "restarted");
    read_tmp(out, buf, sizeof buf);
    assert(strstr(buf, "\xE2\x9C\x98" INDIC_RESET " stopped\n") != NULL ||
           strstr(buf, "\xE2\x9C\x98 stopped\n") != NULL);
    assert(strstr(buf, "\033[K| restarted") != NULL);

    indic_context_destroy(ctx);
    fclose(out);
}

static void test_multi_spinner_styles_and_states(void) {
    FILE *out = tmpfile();
    indic_context *ctx;
    indic_multi *multi;
    indic_multi_slot s0, s1;
    char buf[8192];
    int i;

    assert(out != NULL);
    ctx = indic_context_create(out);
    assert(ctx != NULL);
    assert(indic_context_set_flags(ctx, INDIC_FLAG_FORCE_TTY | INDIC_FLAG_FORCE_COLOR) == 0);
    assert(indic_context_init(ctx) == 1);

    multi = indic_multi_create(ctx);
    assert(multi != NULL);
    s0 = indic_multi_add(multi, "a");
    s1 = indic_multi_add(multi, "b");
    assert(s0 >= 0 && s1 > s0);

    assert(indic_multi_spinner_set_style(multi, s0, INDIC_SPINNER_BRAILLE) == 0);
    assert(indic_multi_spinner_set_style(multi, s1, INDIC_SPINNER_BOUNCING) == 0);

    for (i = 0; i < 20; i++) {
        indic_multi_spinner_tick(multi, s0, "braille");
        indic_multi_spinner_tick(multi, s1, "bounce");
    }

    indic_multi_spinner_fail(multi, s0, "errored");
    indic_multi_spinner_warn(multi, s1, "warned");
    indic_multi_destroy(multi);

    read_tmp(out, buf, sizeof buf);
    assert(strstr(buf, "\xE2\xA0\x8B braille") != NULL);
    assert(strstr(buf, "[=   ] bounce") != NULL);
    assert(strstr(buf, INDIC_RED "\xE2\x9C\x98" INDIC_RESET " errored\n") != NULL);
    assert(strstr(buf, INDIC_YELLOW "!" INDIC_RESET " warned\n") != NULL);

    indic_context_destroy(ctx);
    fclose(out);
}

int main(void) {
    test_preset_frames();
    test_custom_frames_and_styles();
    test_ascii_fallback_and_completion();
    test_auto_throttling();
    test_multi_spinner_styles_and_states();
    puts("spinner tests passed");
    return 0;
}
