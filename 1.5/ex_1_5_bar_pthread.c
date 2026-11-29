/* (i) Χρήση του έτοιμου φράγματος συγχρονισμού της βιβλιοθήκης Pthreads. */
#include "ex_1_5_barrier_common.h"

static const char *impl_name = "pthread_barrier";
static pthread_barrier_t bar;

static void barrier_setup(int T)   { pthread_barrier_init(&bar, NULL, T); }
static void barrier_wait(int id)   { (void)id; pthread_barrier_wait(&bar); }
static void barrier_teardown(void) { pthread_barrier_destroy(&bar); }

#include "ex_1_5_bench.h"
