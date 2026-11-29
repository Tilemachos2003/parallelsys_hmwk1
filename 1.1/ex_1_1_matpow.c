/*
 * Άσκηση 1.1: Υπολογισμός δύναμης πίνακα με σειριακή και παράλληλη εκτέλεση.
 * Εκτέλεση: ./ex_1_1_matpow <n> <p> <num_threads>
 * Οι πολλαπλασιασμοί μοιράζονται στις γραμμές του αποτελέσματος.
 * Τα νήματα δημιουργούνται μία φορά και συγχρονίζονται μετά από κάθε
 * πολλαπλασιασμό, ώστε να είναι έτοιμα τα δεδομένα πριν χρησιμοποιηθούν.
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <pthread.h>

typedef double elem_t;

static double now(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

/* Υπολογισμός συγκεκριμένων γραμμών του γινομένου A * B. */
static void mul_rows(const elem_t *A, const elem_t *B, elem_t *C,
                     int n, int r0, int r1)
{
    for (int i = r0; i < r1; i++) {
        elem_t *Ci = C + (size_t)i * n;
        memset(Ci, 0, (size_t)n * sizeof(elem_t));
        for (int k = 0; k < n; k++) {
            elem_t a = A[(size_t)i * n + k];
            const elem_t *Bk = B + (size_t)k * n;
            for (int j = 0; j < n; j++)
                Ci[j] += a * Bk[j];
        }
    }
}

static void identity(elem_t *M, int n)
{
    memset(M, 0, (size_t)n * n * sizeof(elem_t));
    for (int i = 0; i < n; i++)
        M[(size_t)i * n + i] = 1.0;
}

// Σειριακά
/* Επιστρέφει τον πίνακα που περιέχει το αποτέλεσμα. */
static elem_t *matrix_power_serial(const elem_t *A, long p, int n,
                                   elem_t *bufs[3])
{
    elem_t *res = bufs[0], *base = bufs[1], *temp = bufs[2], *t;
    identity(res, n);
    memcpy(base, A, (size_t)n * n * sizeof(elem_t));

    while (p > 0) {
        if (p % 2 == 1) {
            mul_rows(res, base, temp, n, 0, n);
            t = res; res = temp; temp = t;
        }
        if (p > 1) {
            mul_rows(base, base, temp, n, 0, n);
            t = base; base = temp; temp = t;
        }
        p /= 2;
    }
    return res;
}

// Παράλληλα
typedef struct {
    int id, nthreads, n;
    long p;
    elem_t *bufs[3];          /* κοινοί πίνακες για τον υπολογισμό */
    elem_t *result;           /* αποτέλεσμα που ορίζει το νήμα 0 */
    pthread_barrier_t *bar;
} targs_t;

static void *worker(void *arg)
{
    targs_t *a = (targs_t *)arg;
    int n = a->n, id = a->id, T = a->nthreads;
    long p = a->p;

    /* Μοιράζουμε τις γραμμές όσο πιο ισότιμα γίνεται στα νήματα. */
    int base_rows = n / T, extra = n % T;
    int r0 = id * base_rows + (id < extra ? id : extra);
    int r1 = r0 + base_rows + (id < extra ? 1 : 0);

    /* Κάθε νήμα κρατά τα δικά του αντίγραφα των δεικτών. */
    elem_t *res = a->bufs[0], *base = a->bufs[1], *temp = a->bufs[2], *t;

    while (p > 0) {
        if (p % 2 == 1) {
            mul_rows(res, base, temp, n, r0, r1);
            pthread_barrier_wait(a->bar);       /* Περιμένουμε να ολοκληρωθεί ο πίνακας. */
            t = res; res = temp; temp = t;
        }
        if (p > 1) {
            mul_rows(base, base, temp, n, r0, r1);
            pthread_barrier_wait(a->bar);
            t = base; base = temp; temp = t;
        }
        p /= 2;
    }
    if (id == 0)
        a->result = res;
    return NULL;
}

static elem_t *matrix_power_parallel(const elem_t *A, long p, int n, int T,
                                     elem_t *bufs[3])
{
    identity(bufs[0], n);
    memcpy(bufs[1], A, (size_t)n * n * sizeof(elem_t));

    pthread_barrier_t bar;
    pthread_barrier_init(&bar, NULL, T);

    pthread_t *th = malloc(T * sizeof(pthread_t));
    targs_t *args = malloc(T * sizeof(targs_t));
    for (int i = 0; i < T; i++) {
        args[i] = (targs_t){ .id = i, .nthreads = T, .n = n, .p = p,
                             .bufs = { bufs[0], bufs[1], bufs[2] },
                             .result = NULL, .bar = &bar };
        pthread_create(&th[i], NULL, worker, &args[i]);
    }
    for (int i = 0; i < T; i++)
        pthread_join(th[i], NULL);

    elem_t *r = args[0].result;
    pthread_barrier_destroy(&bar);
    free(th);
    free(args);
    return r;
}

// Έλεγχος
static int verify(const elem_t *X, const elem_t *Y, size_t cnt, double *maxrel)
{
    int ok = 1;
    *maxrel = 0.0;
    for (size_t i = 0; i < cnt; i++) {
        if (X[i] == Y[i]) continue;           /* Καλύπτει και την περίπτωση inf == inf. */
        double d = fabs(X[i] - Y[i]);
        double s = fmax(fabs(X[i]), fabs(Y[i]));
        double rel = d / (s > 1.0 ? s : 1.0);
        if (rel > *maxrel) *maxrel = rel;
        if (!(rel <= 1e-9)) ok = 0;           /* Αν η διαφορά είναι NaN, ο έλεγχος αποτυγχάνει. */
    }
    return ok;
}

int main(int argc, char **argv)
{
    if (argc != 4) {
        fprintf(stderr, "Usage: %s <n> <p> <num_threads>\n", argv[0]);
        return 1;
    }
    int n = atoi(argv[1]);
    long p = atol(argv[2]);
    int T = atoi(argv[3]);
    if (n <= 0 || p < 0 || T <= 0) {
        fprintf(stderr, "n>0, p>=0, threads>0 required\n");
        return 1;
    }
    if (T > n) T = n;                          /* Δεν χρειάζονται περισσότερα νήματα από γραμμές. */

    // Δημιουργία και αρχικοποίηση
    double t0 = now();
    size_t bytes = (size_t)n * n * sizeof(elem_t);
    elem_t *A = malloc(bytes);
    elem_t *sb[3], *pb[3];
    for (int i = 0; i < 3; i++) {
        sb[i] = malloc(bytes);
        pb[i] = malloc(bytes);
    }
    if (!A || !sb[0] || !sb[1] || !sb[2] || !pb[0] || !pb[1] || !pb[2]) {
        fprintf(stderr, "out of memory\n");
        return 1;
    }
    srand(12345);
    for (size_t i = 0; i < (size_t)n * n; i++)
        A[i] = (double)rand() / ((double)RAND_MAX + 1.0);   /* Τιμή από 0 μέχρι και λίγο κάτω από 1. */
    double t_init = now() - t0;

    // Σειριακός υπολογισμός
    t0 = now();
    elem_t *Rs = matrix_power_serial(A, p, n, sb);
    double t_ser = now() - t0;

    // Παράλληλος υπολογισμός
    t0 = now();
    elem_t *Rp = matrix_power_parallel(A, p, n, T, pb);
    double t_par = now() - t0;

    // Έλεγχος αποτελεσμάτων
    double maxrel;
    int ok = verify(Rs, Rp, (size_t)n * n, &maxrel);

    printf("n=%d p=%ld threads=%d\n", n, p, T);
    printf("Init time     : %.6f s\n", t_init);
    printf("Serial time   : %.6f s\n", t_ser);
    printf("Parallel time : %.6f s\n", t_par);
    printf("Speedup       : %.3f\n", t_ser / t_par);
    printf("Verification  : %s (max rel. diff = %g)\n",
           ok ? "PASSED" : "FAILED", maxrel);

    free(A);
    for (int i = 0; i < 3; i++) { free(sb[i]); free(pb[i]); }
    return ok ? 0 : 2;
}
