/*
 * (iv) Φραγμα συγχρονισμού σε μορφή δέντρου με ενεργή αναμονή.
 * Τα νήματα ομαδοποιούνται ανά RADIX σε κόμβους φύλλων και οι κόμβοι
 * οργανώνονται σε επίπεδα μέχρι να φτάσουν στη ρίζα. Κάθε κόμβος έχει
 * μετρητή και γνωρίζει πόσα νήματα ή παιδιά περιμένει.
 * Όταν φτάσει το τελευταίο νήμα ενός κόμβου, μηδενίζει τον μετρητή
 * και συνεχίζει προς τον γονικό κόμβο. Στη ρίζα αλλάζει η κοινή κατάσταση
 * και ελευθερώνονται όλα τα νήματα. Έτσι το φράγμα μπορεί να ξαναχρησιμοποιηθεί.
 * Η ομαδοποίηση μειώνει τον ανταγωνισμό στον μετρητή.
 * Η τιμή RADIX αλλάζει κατά τη μεταγλώττιση, για παράδειγμα με -DRADIX=4.
 */
#include "ex_1_5_barrier_common.h"

#ifndef RADIX
#define RADIX 2
#endif

typedef struct {
    alignas(64) int count;
    int expected;
    int parent;                 /* Δείκτης στον γονικό κόμβο ή -1 στη ρίζα. */
} node_t;

static const char *impl_name = "combining_tree_barrier";
static node_t *nodes;
static struct { alignas(64) int sense; } glob;
static struct { alignas(64) int s; } local[MAXT];

static void barrier_setup(int T)
{
    /* Πρώτο πέρασμα: υπολογίζουμε το μέγεθος κάθε επιπέδου του δέντρου. */
    int level_size[64], level_first[64], levels = 0, total = 0;
    int m = (T + RADIX - 1) / RADIX;
    for (;;) {
        level_size[levels] = m;
        level_first[levels] = total;
        total += m;
        levels++;
        if (m == 1) break;
        m = (m + RADIX - 1) / RADIX;
    }
    nodes = aligned_alloc(64, ((size_t)total * sizeof(node_t) + 63) / 64 * 64);
    memset(nodes, 0, (size_t)total * sizeof(node_t));

    /* Δεύτερο πέρασμα: ορίζουμε τους μετρητές και τους γονικούς κόμβους. */
    int below = T;              /* Πλήθος στοιχείων που φτάνουν σε αυτό το επίπεδο. */
    for (int l = 0; l < levels; l++) {
        for (int k = 0; k < level_size[l]; k++) {
            node_t *nd = &nodes[level_first[l] + k];
            int rem = below - k * RADIX;
            nd->expected = rem < RADIX ? rem : RADIX;
            nd->count = 0;
            nd->parent = (l + 1 < levels) ? level_first[l + 1] + k / RADIX : -1;
        }
        below = level_size[l];
    }
    glob.sense = 0;
    for (int i = 0; i < MAXT; i++) local[i].s = 0;
}

static void barrier_wait(int id)
{
    int my = !local[id].s;
    local[id].s = my;

    int n = id / RADIX;         /* Κόμβος φύλλου στον οποίο ανήκει το νήμα. */
    for (;;) {
        node_t *nd = &nodes[n];
        if (__atomic_add_fetch(&nd->count, 1, __ATOMIC_ACQ_REL) == nd->expected) {
            __atomic_store_n(&nd->count, 0, __ATOMIC_RELAXED);   /* Μηδενίζουμε τον μετρητή για επόμενη χρήση. */
            if (nd->parent < 0) {                                /* Στη ρίζα ελευθερώνονται όλα τα νήματα. */
                __atomic_store_n(&glob.sense, my, __ATOMIC_RELEASE);
                return;
            }
            n = nd->parent;                                      /* Το τελευταίο νήμα συνεχίζει προς τον γονέα. */
        } else {
            while (__atomic_load_n(&glob.sense, __ATOMIC_ACQUIRE) != my)
                cpu_relax();
            return;
        }
    }
}

static void barrier_teardown(void) { free(nodes); }

#include "ex_1_5_bench.h"
