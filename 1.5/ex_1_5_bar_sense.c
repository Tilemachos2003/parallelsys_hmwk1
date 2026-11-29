/*
 * (iii) Κεντρικό φράγμα με αντιστροφή κατάστασης και ενεργή αναμονή.
 * Όλα τα νήματα χρησιμοποιούν έναν κοινό μετρητή και μια κοινή κατάσταση.
 * Κάθε νήμα έχει επίσης τη δική του τοπική κατάσταση, την οποία αλλάζει
 * σε κάθε χρήση του φράγματος. Το τελευταίο νήμα μηδενίζει τον μετρητή
 * και αλλάζει την κοινή κατάσταση, ενώ τα υπόλοιπα περιμένουν.
 * Η εναλλαγή της κατάστασης επιτρέπει την επαναχρησιμοποίηση του φράγματος.
 */
#include "ex_1_5_barrier_common.h"

static const char *impl_name = "sense_reversal_barrier";

static struct { alignas(64) int count; } cnt;       /* Ο μετρητής βρίσκεται σε ξεχωριστή γραμμή cache. */
static struct { alignas(64) int sense; } glob;      /* Η κοινή κατάσταση βρίσκεται σε ξεχωριστή γραμμή cache. */
static struct { alignas(64) int s; } local[MAXT];   /* Κάθε νήμα έχει δική του κατάσταση. */
static int nthreads;

static void barrier_setup(int T)
{
    nthreads = T; cnt.count = 0; glob.sense = 0;
    for (int i = 0; i < MAXT; i++) local[i].s = 0;
}

static void barrier_wait(int id)
{
    int my = !local[id].s;
    local[id].s = my;

    if (__atomic_add_fetch(&cnt.count, 1, __ATOMIC_ACQ_REL) == nthreads) {
        __atomic_store_n(&cnt.count, 0, __ATOMIC_RELAXED);
        __atomic_store_n(&glob.sense, my, __ATOMIC_RELEASE);
    } else {
        while (__atomic_load_n(&glob.sense, __ATOMIC_ACQUIRE) != my)
            cpu_relax();
    }
}

static void barrier_teardown(void) {}

#include "ex_1_5_bench.h"
