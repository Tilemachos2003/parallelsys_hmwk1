/*
 * Άσκηση 1.4: Προσομοίωση τραπεζικών λογαριασμών.
 * Εκτέλεση: ./ex_1_4_bank <accounts> <tx_per_thread> <balance_pct> <scheme> <threads> [sleep_us]
 * Το πρόγραμμα δέχεται αριθμό λογαριασμών, συναλλαγών, ερωτημάτων υπολοίπου,
 * τρόπο συγχρονισμού και αριθμό νημάτων. Προαιρετικά ορίζεται καθυστέρηση.
 * Υλοποιούνται καθολικά ή ανά λογαριασμό mutex και rwlock.
 * Στις μεταφορές, τα κλειδώματα αποκτώνται με αύξουσα σειρά λογαριασμού
 * για να αποφεύγεται το αδιέξοδο.
 * Στο τέλος ελέγχουμε ότι διατηρείται το συνολικό ποσό και δεν υπάρχουν
 * αρνητικά υπόλοιπα.
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <pthread.h>

enum { COARSE_MUTEX, COARSE_RW, FINE_MUTEX, FINE_RW };

static long  n_acc, tx_per_thread, nthreads;
static int   balance_pct, scheme;
static useconds_t sleep_us;

static long *balance;                       /* Κοινός πίνακας υπολοίπων. */
static pthread_mutex_t  g_mtx = PTHREAD_MUTEX_INITIALIZER;
static pthread_rwlock_t g_rw  = PTHREAD_RWLOCK_INITIALIZER;
static pthread_mutex_t  *f_mtx;
static pthread_rwlock_t *f_rw;

typedef struct { long id; long sum; } targ_t;

static double now(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

// Ερώτημα υπολοίπου
static long query(long acc)
{
    long v;
    switch (scheme) {
    case COARSE_MUTEX:
        pthread_mutex_lock(&g_mtx);
        v = balance[acc];
        if (sleep_us) usleep(sleep_us);
        pthread_mutex_unlock(&g_mtx);
        break;
    case COARSE_RW:
        pthread_rwlock_rdlock(&g_rw);
        v = balance[acc];
        if (sleep_us) usleep(sleep_us);
        pthread_rwlock_unlock(&g_rw);
        break;
    case FINE_MUTEX:
        pthread_mutex_lock(&f_mtx[acc]);
        v = balance[acc];
        if (sleep_us) usleep(sleep_us);
        pthread_mutex_unlock(&f_mtx[acc]);
        break;
    default: /* Χρήση rwlock ανά λογαριασμό. */
        pthread_rwlock_rdlock(&f_rw[acc]);
        v = balance[acc];
        if (sleep_us) usleep(sleep_us);
        pthread_rwlock_unlock(&f_rw[acc]);
        break;
    }
    return v;
}

// Μεταφορά χρημάτων
static void do_transfer(long from, long to, long amount)
{
    if (balance[from] >= amount) {          /* Τα κλειδώματα έχουν ήδη αποκτηθεί. */
        balance[from] -= amount;
        balance[to]   += amount;
    }
}

static void transfer(long from, long to, long amount)
{
    long lo = from < to ? from : to;        /* Κλειδώνουμε πρώτα τον λογαριασμό με μικρότερο δείκτη. */
    long hi = from < to ? to : from;

    switch (scheme) {
    case COARSE_MUTEX:
        pthread_mutex_lock(&g_mtx);
        do_transfer(from, to, amount);
        pthread_mutex_unlock(&g_mtx);
        break;
    case COARSE_RW:
        pthread_rwlock_wrlock(&g_rw);
        do_transfer(from, to, amount);
        pthread_rwlock_unlock(&g_rw);
        break;
    case FINE_MUTEX:
        pthread_mutex_lock(&f_mtx[lo]);
        pthread_mutex_lock(&f_mtx[hi]);
        do_transfer(from, to, amount);
        pthread_mutex_unlock(&f_mtx[hi]);
        pthread_mutex_unlock(&f_mtx[lo]);
        break;
    default: /* Χρήση rwlock ανά λογαριασμό. */
        pthread_rwlock_wrlock(&f_rw[lo]);
        pthread_rwlock_wrlock(&f_rw[hi]);
        do_transfer(from, to, amount);
        pthread_rwlock_unlock(&f_rw[hi]);
        pthread_rwlock_unlock(&f_rw[lo]);
        break;
    }
}

static void *worker(void *arg)
{
    targ_t *ta = (targ_t *)arg;
    unsigned int seed = 7919u * (unsigned)(ta->id + 1);
    long sum = 0;                           /* Τοπικό άθροισμα των υπολοίπων που διαβάστηκαν. */

    for (long i = 0; i < tx_per_thread; i++) {
        if ((int)(rand_r(&seed) % 100) < balance_pct) {
            long acc = rand_r(&seed) % n_acc;
            sum += query(acc);
        } else {
            long from = rand_r(&seed) % n_acc;
            long to   = rand_r(&seed) % n_acc;
            if (from == to) continue;       /* Δεν χρειάζεται μεταφορά στον ίδιο λογαριασμό. */
            long amount = 1 + rand_r(&seed) % 100;
            transfer(from, to, amount);
        }
    }
    ta->sum = sum;
    return NULL;
}

static int parse_scheme(const char *s)
{
    if (!strcmp(s, "coarse-mutex") || !strcmp(s, "0"))  return COARSE_MUTEX;
    if (!strcmp(s, "coarse-rwlock") || !strcmp(s, "1")) return COARSE_RW;
    if (!strcmp(s, "fine-mutex") || !strcmp(s, "2"))    return FINE_MUTEX;
    if (!strcmp(s, "fine-rwlock") || !strcmp(s, "3"))   return FINE_RW;
    return -1;
}

int main(int argc, char **argv)
{
    if (argc < 6) {
        fprintf(stderr,
            "Usage: %s <accounts> <tx_per_thread> <balance_pct> "
            "<coarse-mutex|coarse-rwlock|fine-mutex|fine-rwlock> <threads> [sleep_us]\n",
            argv[0]);
        return 1;
    }
    n_acc         = atol(argv[1]);
    tx_per_thread = atol(argv[2]);
    balance_pct   = atoi(argv[3]);
    scheme        = parse_scheme(argv[4]);
    nthreads      = atol(argv[5]);
    sleep_us      = argc > 6 ? (useconds_t)atol(argv[6]) : 0;
    if (n_acc < 2 || tx_per_thread < 0 || balance_pct < 0 || balance_pct > 100 ||
        scheme < 0 || nthreads <= 0) {
        fprintf(stderr, "invalid arguments\n");
        return 1;
    }

    // Δέσμευση μνήμης και αρχικοποίηση
    balance = malloc(n_acc * sizeof(long));
    unsigned int seed = 42;
    long initial_total = 0;
    for (long i = 0; i < n_acc; i++) {
        balance[i] = rand_r(&seed) % 1000;
        initial_total += balance[i];
    }
    if (scheme == FINE_MUTEX) {
        f_mtx = malloc(n_acc * sizeof(pthread_mutex_t));
        for (long i = 0; i < n_acc; i++) pthread_mutex_init(&f_mtx[i], NULL);
    } else if (scheme == FINE_RW) {
        f_rw = malloc(n_acc * sizeof(pthread_rwlock_t));
        for (long i = 0; i < n_acc; i++) pthread_rwlock_init(&f_rw[i], NULL);
    }

    pthread_t *th = malloc(nthreads * sizeof(pthread_t));
    targ_t *ta = malloc(nthreads * sizeof(targ_t));

    // Παράλληλη εκτέλεση
    double t0 = now();
    for (long t = 0; t < nthreads; t++) {
        ta[t].id = t;
        pthread_create(&th[t], NULL, worker, &ta[t]);
    }
    for (long t = 0; t < nthreads; t++)
        pthread_join(th[t], NULL);
    double t_par = now() - t0;

    // Έλεγχος αποτελεσμάτων
    long final_total = 0, read_sum = 0;
    int negative = 0;
    for (long i = 0; i < n_acc; i++) {
        final_total += balance[i];
        if (balance[i] < 0) negative = 1;
    }
    for (long t = 0; t < nthreads; t++) read_sum += ta[t].sum;
    int ok = (final_total == initial_total) && !negative;

    printf("accounts=%ld tx/thread=%ld balance%%=%d scheme=%s threads=%ld sleep_us=%u\n",
           n_acc, tx_per_thread, balance_pct, argv[4], nthreads, (unsigned)sleep_us);
    printf("Initial total : %ld\nFinal total   : %ld\n", initial_total, final_total);
    printf("Sum of balances read by all threads: %ld\n", read_sum);
    printf("Verification  : %s\n", ok ? "PASSED" : "FAILED");
    printf("Parallel time : %.6f s\n", t_par);
    printf("time_s=%.6f\n", t_par);

    free(balance); free(th); free(ta); free(f_mtx); free(f_rw);
    return ok ? 0 : 2;
}
