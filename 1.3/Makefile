CC     = gcc
CFLAGS = -O2 -Wall -Wextra -pthread

all: ex_1_3_stats ex_1_3_stats_padded

ex_1_3_stats: ex_1_3_stats.c
	$(CC) $(CFLAGS) -o $@ $<

ex_1_3_stats_padded: ex_1_3_stats.c
	$(CC) $(CFLAGS) -DPADDED -o $@ $<

clean:
	rm -f ex_1_3_stats ex_1_3_stats_padded
