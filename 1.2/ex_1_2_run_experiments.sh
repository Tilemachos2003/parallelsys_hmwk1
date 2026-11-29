#!/bin/bash
# Averages REPS runs for every (threads, iters, method). Output: CSV
REPS=4
echo "threads,iters,method,avg_time_s"
for T in 1 2 4 8; do
 for I in 100000 1000000 10000000; do
  for M in mutex rwlock atomic; do
   sum=0
   for r in $(seq $REPS); do
     t=$(./ex_1_2_counter $T $I $M | sed -n 's/.*time_s=\(.*\)/\1/p')
     sum=$(echo "$sum + $t" | bc -l)
   done
   LC_ALL=C printf "%d,%d,%s,%.6f\n" $T $I $M $(echo "$sum / $REPS" | bc -l)
  done
 done
done
