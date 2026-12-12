#define INDIC_IMPLEMENTATION
#include "../indic.h"

#include <assert.h>
#include <sys/wait.h>
#include <unistd.h>

static void check_signal_cleanup(int sig) {
    char path[] = "/tmp/indic-signal-XXXXXX";
    char output[4096];
    int fd = mkstemp(path);
    pid_t pid;
    int status;
    FILE *stream;
    size_t bytes;

    assert(fd >= 0);
    close(fd);

    pid = fork();
    assert(pid >= 0);
    if (pid == 0) {
        FILE *child = fopen(path, "w");
        if (!child) _exit(1);
        if (setenv("TERM", "dumb", 1) != 0) _exit(2);
        if (unsetenv("NO_COLOR") != 0) _exit(3);
        if (indic_set_output(child) != 0) _exit(4);
        if (indic_set_flags(INDIC_FLAG_FORCE_TTY) != 0) _exit(5);
        if (indic_init() != 1) _exit(6);
        indic_cursor_hide();
        raise(sig);
        _exit(7); /* The re-raised signal should terminate the child. */
    }

    assert(waitpid(pid, &status, 0) == pid);
    assert(WIFSIGNALED(status));
    assert(WTERMSIG(status) == sig);

    stream = fopen(path, "r");
    assert(stream != NULL);
    bytes = fread(output, 1, sizeof output - 1, stream);
    output[bytes] = '\0';
    fclose(stream);
    unlink(path);

    assert(strstr(output, "\033[?25l") != NULL);
    assert(strstr(output, "\033[?25h") != NULL);
    assert(strstr(output, INDIC_RESET) != NULL);
}

int main(void) {
    check_signal_cleanup(SIGINT);
    check_signal_cleanup(SIGTERM);

    puts("signal cleanup test passed");
    return 0;
}
