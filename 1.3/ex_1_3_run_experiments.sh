#!/bin/bash
# Compares unpadded vs padded array_stats; REPS runs averaged. CSV output.
REPS=4
echo "elements,version,serial_avg,parallel_avg,speedup"
for N in 100000 1000000 10000000 100000000; do
 for V in ex_1_3_stats ex_1_3_stats_padded; do
  ser=0; par=0
  for r in $(seq $REPS); do
    out=$(./$V $N)
    s=$(echo "$out" | awk '/Serial time/{print $4}')
    p=$(echo "$out" | awk '/Parallel time/{print $4}')
    ser=$(echo "$ser + $s" | bc -l); par=$(echo "$par + $p" | bc -l)
  done
  ser=$(echo "$ser / $REPS" | bc -l); par=$(echo "$par / $REPS" | bc -l)
  LC_ALL=C printf "%d,%s,%.6f,%.6f,%.3f\n" $N $V $ser $par $(echo "$ser / $par" | bc -l)
 done
done
