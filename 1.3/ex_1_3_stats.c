/*
 * Άσκηση 1.3: Στατιστικά τεσσάρων πινάκων ακεραίων, με ένα νήμα ανά πίνακα.
 * Εκτέλεση: ./ex_1_3_stats <elements_per_array>
 * Η έκδοση με padding ευθυγραμμίζει τα δεδομένα σε όριο 64 bytes.
 * Κάθε νήμα ενημερώνει το δικό του στοιχείο, οπότε δεν χρειάζεται κλείδωμα.
 * Χωρίς padding μπορεί να εμφανιστεί ψευδής διαμοιρασμός στην κρυφή μνήμη.
 * Χρησιμοποιούμε volatile για να γίνονται οι ενημερώσεις μέσα στον βρόχο.
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <pthread.h>

#define NUM_THREADS 4
#define CACHE_LINE  64

#ifdef PADDED
typedef struct {
    long long int nr_of_elements_equal_to_zero;
    long long int nr_of_elements_equal_to_one;
    long long int nr_of_elements_greater_than_one;
} __attribute__((aligned(CACHE_LINE))) array_stats;   /* Το μέγεθος είναι 64 bytes. */
#else
typedef struct {
    long long int nr_of_elements_equal_to_zero;
    long long int nr_of_elements_equal_to_one;
    long long int nr_of_elements_greater_than_one;
} array_stats;                                         /* Το μέγεθος είναι 24 bytes. */
#endif

array_stats all_stats[NUM_THREADS] __attribute__((aligned(CACHE_LINE)));
static array_stats serial_stats[NUM_THREADS];

static int *arrays[NUM_THREADS];
static long nelems;

static double now(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

static void *analyze(void *arg)
{
    long id = (long)arg;
    const int *a = arrays[id];
    volatile array_stats *s = &all_stats[id];   /* Για να γίνονται οι ενημερώσεις μέσα στον βρόχο. */

    for (long i = 0; i < nelems; i++) {
        int v = a[i];
        if (v == 0)      s->nr_of_elements_equal_to_zero++;
        else if (v == 1) s->nr_of_elements_equal_to_one++;
        else             s->nr_of_elements_greater_than_one++;
    }
    return NULL;
}

static void analyze_serial(void)
{
    for (int t = 0; t < NUM_THREADS; t++) {
        const int *a = arrays[t];
        array_stats *s = &serial_stats[t];
        for (long i = 0; i < nelems; i++) {
            int v = a[i];
            if (v == 0)      s->nr_of_elements_equal_to_zero++;
            else if (v == 1) s->nr_of_elements_equal_to_one++;
            else             s->nr_of_elements_greater_than_one++;
        }
    }
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <elements_per_array>\n", argv[0]);
        return 1;
    }
    nelems = atol(argv[1]);
    if (nelems <= 0) return 1;

    // Δέσμευση μνήμης και αρχικοποίηση με τιμές 0 έως 9
    double t0 = now();
    for (int t = 0; t < NUM_THREADS; t++) {
        arrays[t] = malloc(nelems * sizeof(int));
        if (!arrays[t]) { fprintf(stderr, "out of memory\n"); return 1; }
        unsigned int seed = 1000 + t;
        for (long i = 0; i < nelems; i++)
            arrays[t][i] = rand_r(&seed) % 10;
    }
    memset(all_stats, 0, sizeof(all_stats));
    memset(serial_stats, 0, sizeof(serial_stats));
    double t_init = now() - t0;

    // Σειριακή εκτέλεση
    t0 = now();
    analyze_serial();
    double t_ser = now() - t0;

    // Παράλληλη εκτέλεση με τέσσερα νήματα
    pthread_t th[NUM_THREADS];
    t0 = now();
    for (long t = 0; t < NUM_THREADS; t++)
        pthread_create(&th[t], NULL, analyze, (void *)t);
    for (int t = 0; t < NUM_THREADS; t++)
        pthread_join(th[t], NULL);
    double t_par = now() - t0;

    // Έλεγχος αποτελεσμάτων
    int ok = 1;
    for (int t = 0; t < NUM_THREADS; t++) {
        ok &= all_stats[t].nr_of_elements_equal_to_zero ==
              serial_stats[t].nr_of_elements_equal_to_zero;
        ok &= all_stats[t].nr_of_elements_equal_to_one ==
              serial_stats[t].nr_of_elements_equal_to_one;
        ok &= all_stats[t].nr_of_elements_greater_than_one ==
              serial_stats[t].nr_of_elements_greater_than_one;
        ok &= (all_stats[t].nr_of_elements_equal_to_zero +
               all_stats[t].nr_of_elements_equal_to_one +
               all_stats[t].nr_of_elements_greater_than_one) == nelems;
    }

    printf("elements/array=%ld sizeof(array_stats)=%zu\n", nelems, sizeof(array_stats));
    printf("Init time     : %.6f s\n", t_init);
    printf("Serial time   : %.6f s\n", t_ser);
    printf("Parallel time : %.6f s\n", t_par);
    printf("Speedup       : %.3f\n", t_ser / t_par);
    printf("Verification  : %s\n", ok ? "PASSED" : "FAILED");
    printf("time_s=%.6f\n", t_par);

    for (int t = 0; t < NUM_THREADS; t++) free(arrays[t]);
    return ok ? 0 : 2;
}
