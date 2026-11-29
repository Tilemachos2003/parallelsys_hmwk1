/*
 * (ii) Φράγμα συγχρονισμού με mutex και μεταβλητή συνθήκης.
 * Τα νήματα που φτάνουν νωρίς περιμένουν χωρίς ενεργή αναμονή.
 * Το τελευταίο νήμα ειδοποιεί τα υπόλοιπα με broadcast.
 * Το φράγμα μπορεί να χρησιμοποιηθεί ξανά. Ο μετρητής γενιάς βοηθά
 * να αντιμετωπίζονται οι άσκοπες αφυπνίσεις και ο συγχρονισμός των νημάτων.
 */
#include "ex_1_5_barrier_common.h"

static const char *impl_name = "cond_var_barrier";
static int counter, nthreads, generation;
static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  cond  = PTHREAD_COND_INITIALIZER;

static void barrier_setup(int T) { nthreads = T; counter = 0; generation = 0; }

static void barrier_wait(int id)
{
    (void)id;
    pthread_mutex_lock(&mutex);
    int my_gen = generation;
    counter++;
    if (counter == nthreads) {          /* Το τελευταίο νήμα ανοίγει το φράγμα. */
        counter = 0;
        generation++;
        pthread_cond_broadcast(&cond);
    } else {
        while (my_gen == generation)    /* Περιμένουμε μέχρι να αλλάξει η γενιά. */
            pthread_cond_wait(&cond, &mutex);
    }
    pthread_mutex_unlock(&mutex);
}

static void barrier_teardown(void) {}

#include "ex_1_5_bench.h"
