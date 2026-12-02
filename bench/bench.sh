#!/usr/bin/env bash
set -euo pipefail

BINS=(
  "./bin/glibc_bench"
  "./bin/jemalloc_bench"
  "./bin/mimalloc_bench"
  "./bin/tcmalloc_bench"
  "./bin/salloc_bench"
)

# Matching arguments for each binary index above
ARGS=(
  "glibc.txt"
  "jemalloc.txt"
  "mimalloc.txt"
  "tcmalloc.txt"
  "salloc.txt"
)

CORES="0,2,4,6"   
RUNS=5

mkdir -p results

for run in $(seq 1 "$RUNS"); do
  for i in "${!BINS[@]}"; do
    bin="${BINS[$i]}"
    arg="${ARGS[$i]}"
    name=$(basename "$bin")

    echo "[Run $run/$RUNS] $name $arg"
    sync
    sleep 3 # Let CPU thermals & Windows background activity settle

    # Word-split $arg intentionally so flags pass as separate arguments
    # shellcheck disable=SC2086
    env -i PATH="/usr/bin:/bin" LC_ALL=C.UTF-8 \
      setarch "$(uname -m)" -R \
      taskset -c "$CORES" \
      /usr/bin/time -v -o "results/${name}_run${run}.time" \
      "$bin" $arg > "results/${name}_run${run}.out" 2>&1
  done
done
