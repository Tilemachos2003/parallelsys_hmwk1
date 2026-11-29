#!/bin/bash
# Fixed 4 threads. Varies accounts, tx/thread, balance% and scheme. REPS averaged. CSV.
REPS=4
T=4
SLEEP=${1:-0}     # optional: ./run_experiments.sh 10   -> 10us inside query critical section
echo "accounts,tx_per_thread,balance_pct,scheme,sleep_us,avg_time_s"
for A in 16 1024 100000; do
 for TX in 100000 1000000; do
  for P in 0 50 90 100; do
   for S in coarse-mutex coarse-rwlock fine-mutex fine-rwlock; do
    sum=0
    for r in $(seq $REPS); do
      t=$(./ex_1_4_bank $A $TX $P $S $T $SLEEP | sed -n 's/^time_s=//p')
      sum=$(echo "$sum + $t" | bc -l)
    done
    LC_ALL=C printf "%d,%d,%d,%s,%d,%.6f\n" $A $TX $P $S $SLEEP $(echo "$sum / $REPS" | bc -l)
   done
  done
 done
done
