#define _POSIX_C_SOURCE 200809L
#define INDIC_IMPLEMENTATION
#include "../indic.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static void read_tmp(FILE *f, char *buf, size_t size) {
    size_t n;
    fflush(f);
    rewind(f);
    n = fread(buf, 1, size - 1, f);
    buf[n] = '\0';
}

static void test_logging_with_active_bar_and_spinner(void) {
    FILE *ansi_out = tmpfile();
    FILE *plain_out = tmpfile();
    indic_context *ctx;
    indic_context *plain;
    indic_progress_options opts = { 10, 0, 0 };
    char buf[8192];

    assert(ansi_out != NULL && plain_out != NULL);

    ctx = indic_context_create(ansi_out);
    assert(ctx != NULL);
    assert(indic_context_set_flags(ctx, INDIC_FLAG_FORCE_TTY | INDIC_FLAG_FORCE_COLOR) == 0);
    assert(indic_context_init(ctx) == 1);

    /* Active progress bar is cleared before log and re-rendered below it. */
    indic_context_progress_update_ex(ctx, "Fetch", 0.5, &opts);
    indic_context_log_info(ctx, "mirror %s", "eu-west");
    indic_context_log_warn(ctx, "retrying %d", 2);
    indic_context_progress_reset(ctx);

    /* Active spinner is cleared before log and re-rendered below it. */
    indic_context_spinner_tick(ctx, "linking");
    indic_context_log_ok(ctx, "linked %d objects", 42);
    indic_context_log_error(ctx, "missing %s", "foo.o");
    indic_context_spinner_done(ctx, "finished");

    read_tmp(ansi_out, buf, sizeof buf);
    assert(strstr(buf, INDIC_CYAN "\xE2\x84\xB9" INDIC_RESET " mirror eu-west\nFetch [") != NULL);
    assert(strstr(buf, INDIC_YELLOW "!" INDIC_RESET " retrying 2\nFetch [") != NULL);
    assert(strstr(buf, INDIC_GREEN "\xE2\x9C\x94" INDIC_RESET " linked 42 objects\n| linking") != NULL);
    assert(strstr(buf, INDIC_RED "\xE2\x9C\x98" INDIC_RESET " missing foo.o\n| linking") != NULL);

    /* Plain mode emits [tag] prefixes without ANSI sequences. */
    plain = indic_context_create(plain_out);
    assert(plain != NULL);
    assert(indic_context_set_flags(plain, INDIC_FLAG_NONE) == 0);
    assert(indic_context_init(plain) == 0);
    indic_context_log_info(plain, "hello %d", 1);
    indic_context_log_warn(plain, "careful");
    indic_context_log_error(plain, "boom");
    indic_context_log_ok(plain, "great");

    read_tmp(plain_out, buf, sizeof buf);
    assert(strstr(buf, "[info] hello 1\n") != NULL);
    assert(strstr(buf, "[warn] careful\n") != NULL);
    assert(strstr(buf, "[error] boom\n") != NULL);
    assert(strstr(buf, "[ok] great\n") != NULL);

    indic_context_destroy(ctx);
    indic_context_destroy(plain);
    fclose(ansi_out);
    fclose(plain_out);
}

static void test_layout_primitives(void) {
    FILE *out = tmpfile();
    indic_context *ctx;
    char buf[4096];
    const char *keys[2] = { "Host", "Port" };
    const char *vals[2] = { "localhost", "8080" };
    const char *headers[2] = { "Name", "Status" };
    const char *rows[4] = { "alpha", "ok", "beta", "warn" };

    assert(out != NULL);
    assert(setenv("COLUMNS", "30", 1) == 0);
    ctx = indic_context_create(out);
    assert(ctx != NULL);
    assert(indic_context_set_flags(ctx, INDIC_FLAG_ASCII) == 0);
    assert(indic_context_init(ctx) == 0);

    indic_context_hr(ctx, NULL);
    indic_context_hr(ctx, "Summary");
    indic_context_kv(ctx, keys, vals, 2);
    indic_context_table(ctx, headers, rows, 2, 2);

    read_tmp(out, buf, sizeof buf);
    assert(strstr(buf, "-----------------------------\n") != NULL);
    assert(strstr(buf, "-- Summary ------------------\n") != NULL);
    assert(strstr(buf, "Host : localhost\n") != NULL);
    assert(strstr(buf, "Port : 8080\n") != NULL);
    assert(strstr(buf, "Name  | Status\n") != NULL);
    assert(strstr(buf, "------+-------\n") != NULL);
    assert(strstr(buf, "alpha | ok    \n") != NULL);
    assert(strstr(buf, "beta  | warn  \n") != NULL);

    indic_context_destroy(ctx);
    fclose(out);
    assert(unsetenv("COLUMNS") == 0);
}

static void test_interactive_prompts(void) {
    int pfd[2];
    int saved_stdin;
    FILE *out = tmpfile();
    indic_context *ctx;
    const char *input_data = "y\n\nn\nmy-secret-pw\n";
    char secret[64];
    char buf[1024];

    assert(out != NULL);
    assert(pipe(pfd) == 0);
    assert(write(pfd[1], input_data, strlen(input_data)) == (ssize_t)strlen(input_data));
    close(pfd[1]);

    saved_stdin = dup(STDIN_FILENO);
    assert(saved_stdin >= 0);
    assert(dup2(pfd[0], STDIN_FILENO) >= 0);
    close(pfd[0]);

    ctx = indic_context_create(out);
    assert(ctx != NULL);
    assert(indic_context_init(ctx) == 0);

    assert(indic_context_confirm(ctx, "Proceed?", 0) == 1);
    assert(indic_context_confirm(ctx, "Default yes?", 1) == 1);
    assert(indic_context_confirm(ctx, "Decline?", 1) == 0);
    assert(indic_context_prompt_secret(ctx, "Password: ", secret, sizeof secret) == 0);
    assert(strcmp(secret, "my-secret-pw") == 0);

    assert(dup2(saved_stdin, STDIN_FILENO) >= 0);
    close(saved_stdin);

    read_tmp(out, buf, sizeof buf);
    assert(strstr(buf, "Proceed? [y/N] ") != NULL);
    assert(strstr(buf, "Default yes? [Y/n] ") != NULL);
    assert(strstr(buf, "Password: ") != NULL);

    indic_context_destroy(ctx);
    fclose(out);
}

int main(void) {
    test_logging_with_active_bar_and_spinner();
    test_layout_primitives();
    test_interactive_prompts();
    puts("cli_ui tests passed");
    return 0;
}
