#define INDIC_IMPLEMENTATION
#include "../indic.h"

#include <cassert>
#include <cstdio>
#include <cstring>

static void read_tmp(FILE *f, char *buf, size_t size) {
    fflush(f);
    std::rewind(f);
    size_t n = std::fread(buf, 1, size - 1, f);
    buf[n] = '\0';
}

int main() {
    FILE *out = std::tmpfile();
    assert(out != NULL);

    {
        indic::Context ctx(out, INDIC_FLAG_FORCE_TTY | INDIC_FLAG_FORCE_COLOR);
        assert(ctx.valid());
        assert(ctx.get() != NULL);

        {
            indic::CursorGuard cursor(ctx);
            indic::Spinner spin(ctx, "auto-finished", INDIC_SPINNER_BRAILLE);
            spin.tick("working");
            /* CursorGuard restores cursor and Spinner calls done() on scope exit */
        }

        {
            indic::Spinner spin_fail(ctx, "unused");
            spin_fail.tick("failing");
            spin_fail.fail("failed");
        }

        {
            indic::ProgressBar bar(ctx, "Upload");
            bar.update(0.5);
            /* ProgressBar resets active state on scope exit */
        }
        assert(ctx.get()->progress.active == 0);
    }

    char buf[4096];
    read_tmp(out, buf, sizeof buf);
    assert(std::strstr(buf, "\033[?25l") != NULL);
    assert(std::strstr(buf, "\033[?25h") != NULL);
    assert(std::strstr(buf, "\xE2\xA0\x8B working") != NULL);
    assert(std::strstr(buf, INDIC_GREEN "\xE2\x9C\x94" INDIC_RESET " auto-finished\n") != NULL);
    assert(std::strstr(buf, INDIC_RED "\xE2\x9C\x98" INDIC_RESET " failed\n") != NULL);
    assert(std::strstr(buf, "Upload [") != NULL);

    std::fclose(out);
    std::puts("cpp_raii tests passed");
    return 0;
}
