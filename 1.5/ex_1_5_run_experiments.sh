#!/bin/bash
# Runs all four barrier programs for several thread counts / iteration counts.
# REPS runs are averaged. CSV output. Choose thread counts around your core count!
REPS=4
echo "program,threads,iterations,avg_time_s,us_per_barrier"
for P in ex_1_5_bar_pthread ex_1_5_bar_condvar ex_1_5_bar_sense ex_1_5_bar_tree; do
 for T in 2 4 8 16 32 64; do
  for N in 100000 1000000; do
   sum=0
   for r in $(seq $REPS); do
     t=$(timeout 600 ./$P $T $N | sed -n 's/^time_s=//p')
     sum=$(echo "$sum + $t" | bc -l)
   done
   avg=$(echo "$sum / $REPS" | bc -l)
   LC_ALL=C printf "%s,%d,%d,%.6f,%.3f\n" $P $T $N $avg $(echo "$avg / $N * 1000000" | bc -l)
  done
 done
done
