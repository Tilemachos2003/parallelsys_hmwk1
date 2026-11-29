/*
 * Άσκηση 1.2: Κοινός μετρητής που ενημερώνεται από όλα τα νήματα.
 * Εκτέλεση: ./ex_1_2_counter <threads> <iters_per_thread> [mutex|rwlock|atomic|unsafe|all]
 * Με mutex χρησιμοποιείται κλείδωμα σε κάθε αύξηση.
 * Με rwlock παίρνουμε κλείδωμα εγγραφής, επειδή αλλάζουμε την τιμή.
 * Με atomic χρησιμοποιούνται οι ατομικές λειτουργίες του GCC.
 * Η επιλογή unsafe δεν έχει προστασία και δείχνει το πρόβλημα του ανταγωνισμού.
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <pthread.h>

static long nthreads, iters;
static long counter;                    /* Μετρητής που προστατεύεται με κλείδωμα. */
static volatile long unsafe_counter;    /* Η μεταβλητή volatile κρατά τις προσπελάσεις μνήμης. */
static pthread_mutex_t  mtx = PTHREAD_MUTEX_INITIALIZER;
static pthread_rwlock_t rwl = PTHREAD_RWLOCK_INITIALIZER;

static double now(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

static void *w_mutex(void *a)
{
    (void)a;
    for (long i = 0; i < iters; i++) {
        pthread_mutex_lock(&mtx);
        counter++;
        pthread_mutex_unlock(&mtx);
    }
    return NULL;
}

static void *w_rwlock(void *a)
{
    (void)a;
    for (long i = 0; i < iters; i++) {
        pthread_rwlock_wrlock(&rwl);
        counter++;
        pthread_rwlock_unlock(&rwl);
    }
    return NULL;
}

static void *w_atomic(void *a)
{
    (void)a;
    for (long i = 0; i < iters; i++)
        __atomic_fetch_add(&counter, 1, __ATOMIC_RELAXED);
    return NULL;
}

static void *w_unsafe(void *a)
{
    (void)a;
    for (long i = 0; i < iters; i++)
        unsafe_counter++;               /* Η αύξηση δεν είναι ατομική. */
    return NULL;
}

static int run(const char *name, void *(*fn)(void *))
{
    pthread_t *th = malloc(nthreads * sizeof(pthread_t));
    counter = 0;
    unsafe_counter = 0;

    double t0 = now();
    for (long i = 0; i < nthreads; i++)
        pthread_create(&th[i], NULL, fn, NULL);
    for (long i = 0; i < nthreads; i++)
        pthread_join(th[i], NULL);
    double t = now() - t0;
    free(th);

    long final = (fn == w_unsafe) ? unsafe_counter : counter;
    long expected = nthreads * iters;
    int ok = (final == expected);
    printf("%-7s threads=%ld iters=%ld final=%ld expected=%ld %s time_s=%.6f\n",
           name, nthreads, iters, final, expected, ok ? "OK" : "WRONG", t);
    return ok;
}

int main(int argc, char **argv)
{
    if (argc < 3) {
        fprintf(stderr, "Usage: %s <threads> <iters_per_thread> "
                        "[mutex|rwlock|atomic|unsafe|all]\n", argv[0]);
        return 1;
    }
    nthreads = atol(argv[1]);
    iters = atol(argv[2]);
    const char *mode = argc > 3 ? argv[3] : "all";
    if (nthreads <= 0 || iters < 0) return 1;

    int all = !strcmp(mode, "all");
    int rc = 0;
    if (all || !strcmp(mode, "mutex"))  rc |= !run("mutex",  w_mutex);
    if (all || !strcmp(mode, "rwlock")) rc |= !run("rwlock", w_rwlock);
    if (all || !strcmp(mode, "atomic")) rc |= !run("atomic", w_atomic);
    if (!strcmp(mode, "unsafe"))        run("unsafe", w_unsafe); /* Περιμένουμε να εμφανιστεί λανθασμένο αποτέλεσμα. */
    return rc;
}
