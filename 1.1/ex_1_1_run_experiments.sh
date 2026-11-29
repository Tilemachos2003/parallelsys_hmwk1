#!/bin/bash
# Runs every (n, p, threads) combination REPS times and prints averages (CSV).
REPS=4
echo "n,p,threads,serial_avg,parallel_avg,speedup"
for n in 50 128 256 512 1024; do
 for p in 64 96 100; do
  for T in 1 2 4 8; do
   ser=0; par=0
   for r in $(seq 1 $REPS); do
     read s q < <(./ex_1_1_matpow $n $p $T | awk '/Serial time/{s=$4} /Parallel time/{q=$4} END{print s,q}')
     ser=$(echo "$ser + $s" | bc -l); par=$(echo "$par + $q" | bc -l)
   done
   ser=$(echo "$ser / $REPS" | bc -l); par=$(echo "$par / $REPS" | bc -l)
   LC_ALL=C printf "%d,%d,%d,%.6f,%.6f,%.3f\n" $n $p $T $ser $par $(echo "$ser / $par" | bc -l)
  done
 done
done
