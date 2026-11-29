CC     = gcc
CFLAGS = -O2 -Wall -Wextra -pthread
LDLIBS = -lm

all: ex_1_1_matpow

ex_1_1_matpow: ex_1_1_matpow.c
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

clean:
	rm -f ex_1_1_matpow
