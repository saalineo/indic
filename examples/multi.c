#define _POSIX_C_SOURCE 200809L
#define INDIC_IMPLEMENTATION
#include "../indic.h"

#include <pthread.h>
#include <time.h>

typedef struct job_args {
    indic_multi *multi;
    indic_multi_slot slot;
    const char *name;
    int delay_ms;
    int is_spinner;
} job_args;

static void sleep_ms(int ms) {
    struct timespec ts;
    ts.tv_sec = ms / 1000;
    ts.tv_nsec = (long)(ms % 1000) * 1000000L;
    nanosleep(&ts, NULL);
}

static void *run_job(void *opaque) {
    job_args *job = (job_args *)opaque;
    int i;

    if (job->is_spinner) {
        for (i = 0; i < 25; i++) {
            indic_multi_spinner_tick(job->multi, job->slot, job->name);
            sleep_ms(job->delay_ms);
        }
        indic_multi_spinner_done(job->multi, job->slot, "verified checksums");
        return NULL;
    }

    for (i = 0; i <= 20; i++) {
        indic_multi_progress_update(job->multi, job->slot, job->name,
                                    (double)i / 20.0);
        if (i == 10 && strcmp(job->name, "archive.tar.gz") == 0)
            indic_multi_println(job->multi, "mirror switched to CDN-2");
        sleep_ms(job->delay_ms);
    }
    return NULL;
}

int main(void) {
    indic_multi *multi;
    pthread_t threads[3];
    job_args jobs[3];
    int i;

    indic_init();
    indic_cursor_hide();

    multi = indic_multi_create(NULL);
    jobs[0].multi = multi;
    jobs[0].name = "archive.tar.gz";
    jobs[0].delay_ms = 55;
    jobs[0].is_spinner = 0;
    jobs[0].slot = indic_multi_add(multi, "archive.tar.gz queued");

    jobs[1].multi = multi;
    jobs[1].name = "packages.idx";
    jobs[1].delay_ms = 35;
    jobs[1].is_spinner = 0;
    jobs[1].slot = indic_multi_add(multi, "packages.idx queued");

    jobs[2].multi = multi;
    jobs[2].name = "verifying signatures";
    jobs[2].delay_ms = 60;
    jobs[2].is_spinner = 1;
    jobs[2].slot = indic_multi_add(multi, "verifying signatures");

    for (i = 0; i < 3; i++)
        pthread_create(&threads[i], NULL, run_job, &jobs[i]);
    for (i = 0; i < 3; i++)
        pthread_join(threads[i], NULL);

    indic_multi_destroy(multi);
    indic_cursor_show();
    return 0;
}
