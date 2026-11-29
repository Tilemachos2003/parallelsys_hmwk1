/*
 * Common benchmark driver for exercise 1.5.
 * Each barrier implementation (.c file) includes ex_1_5_barrier_common.h, defines the
 * following, and includes THIS header at the very end of the file:
 *     static const char *impl_name;
 *     static void barrier_setup(int nthreads);
 *     static void barrier_wait(int id);      // id = 0..nthreads-1
 *     static void barrier_teardown(void);
 *
 * Usage: ./<program> <threads> <iterations> [check]
 *   check : also verify barrier semantics (adds O(threads) work per iteration)
 *
 * Timing: all threads (and main) meet at a start gate; main starts the clock
 * when the gate opens and stops it after joining, so thread creation is not
 * measured.
 */
#ifndef BENCH_H
#define BENCH_H
#include "ex_1_5_barrier_common.h"

static int  g_T, g_check;
static long g_N;
static pthread_barrier_t start_gate;
static int  g_errors;

typedef struct { alignas(64) volatile long v; } slot_t;
static slot_t slots[MAXT];

static double now(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

static void *thread_main(void *arg)
{
    int id = (int)(long)arg;
    int local_err = 0;

    pthread_barrier_wait(&start_gate);
    for (long i = 0; i < g_N; i++) {
        if (g_check) slots[id].v = i + 1;      /* "I reached iteration i" */
        barrier_wait(id);
        if (g_check)                            /* everyone must have arrived */
            for (int j = 0; j < g_T; j++)
                if (slots[j].v < i + 1) local_err++;
    }
    if (local_err) __atomic_add_fetch(&g_errors, local_err, __ATOMIC_RELAXED);
    return NULL;
}

int main(int argc, char **argv)
{
    if (argc < 3) {
        fprintf(stderr, "Usage: %s <threads> <iterations> [check]\n", argv[0]);
        return 1;
    }
    g_T = atoi(argv[1]);
    g_N = atol(argv[2]);
    g_check = (argc > 3 && !strcmp(argv[3], "check"));
    if (g_T <= 0 || g_T > MAXT || g_N < 0) {
        fprintf(stderr, "invalid arguments (1 <= threads <= %d)\n", MAXT);
        return 1;
    }

    barrier_setup(g_T);
    pthread_barrier_init(&start_gate, NULL, g_T + 1);

    pthread_t *th = malloc(g_T * sizeof(pthread_t));
    for (long i = 0; i < g_T; i++)
        pthread_create(&th[i], NULL, thread_main, (void *)i);

    pthread_barrier_wait(&start_gate);
    double t0 = now();
    for (int i = 0; i < g_T; i++)
        pthread_join(th[i], NULL);
    double t = now() - t0;

    printf("%s threads=%d iterations=%ld cores_online=%ld\n",
           impl_name, g_T, g_N, sysconf(_SC_NPROCESSORS_ONLN));
    printf("Total time        : %.6f s\n", t);
    printf("Time per barrier  : %.3f us\n", g_N ? t / g_N * 1e6 : 0.0);
    if (g_check)
        printf("Verification      : %s\n", g_errors ? "FAILED" : "PASSED");
    printf("time_s=%.6f\n", t);

    pthread_barrier_destroy(&start_gate);
    barrier_teardown();
    free(th);
    return g_errors ? 2 : 0;
}
#endif
