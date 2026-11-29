CC     = gcc
CFLAGS = -O2 -std=gnu11 -Wall -Wextra -pthread
# change the fan-in of the tree barrier with:  make -f ex_1_5_Makefile RADIX=4
RADIX ?= 2

PROGS = ex_1_5_bar_pthread ex_1_5_bar_condvar ex_1_5_bar_sense ex_1_5_bar_tree

all: $(PROGS)

ex_1_5_bar_tree: ex_1_5_bar_tree.c ex_1_5_bench.h ex_1_5_barrier_common.h
	$(CC) $(CFLAGS) -DRADIX=$(RADIX) -o $@ $<

%: %.c ex_1_5_bench.h ex_1_5_barrier_common.h
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f $(PROGS)
