#!/usr/bin/env bash

# ============================================================
# Benchmark de schedulers OpenMP para Tarea A: Mandelbrot
#
# Genera un CSV con tiempos para:
# - default
# - static
# - dynamic
# - guided
#
# Probando diferentes chunk sizes.
# ============================================================

set -e

EXEC="./optimized_openmp"
OUT_CSV="results/csv/scheduler_taskA.csv"
LOG_DIR="results/logs"

WIDTH=1920
HEIGHT=1080
MAX_ITER=500
BLUR_RADIUS=3
THREADS=8

mkdir -p results/csv
mkdir -p results/logs
mkdir -p images

echo "width,height,max_iter,blur_radius,threads,scheduler,chunk,mandelbrot_time,blur_time,save_time,total_time" > "$OUT_CSV"

echo "Running scheduler benchmarks..."
echo "Output CSV: $OUT_CSV"

# ------------------------------------------------------------
# Default scheduler.
# ------------------------------------------------------------
for REP in 1 2 3
do
    PREFIX="images/bench_default_rep${REP}"
    LOG_FILE="${LOG_DIR}/bench_default_rep${REP}.log"

    echo "Running default rep $REP"

    $EXEC $WIDTH $HEIGHT $MAX_ITER $BLUR_RADIUS $THREADS default 0 $PREFIX \
        > "$LOG_FILE"

    awk '/CSV:/{getline; print}' "$LOG_FILE" >> "$OUT_CSV"
done

# ------------------------------------------------------------
# Static, dynamic and guided with different chunk sizes.
# ------------------------------------------------------------
for SCHED in static dynamic guided
do
    for CHUNK in 1 2 4 8 16 32 64
    do
        for REP in 1 2 3
        do
            PREFIX="images/bench_${SCHED}_${CHUNK}_rep${REP}"
            LOG_FILE="${LOG_DIR}/bench_${SCHED}_${CHUNK}_rep${REP}.log"

            echo "Running scheduler=$SCHED chunk=$CHUNK rep=$REP"

            $EXEC $WIDTH $HEIGHT $MAX_ITER $BLUR_RADIUS $THREADS $SCHED $CHUNK $PREFIX \
                > "$LOG_FILE"

            awk '/CSV:/{getline; print}' "$LOG_FILE" >> "$OUT_CSV"
        done
    done
done

echo "Benchmark completed."
echo "Results saved in $OUT_CSV"