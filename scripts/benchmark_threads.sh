#!/usr/bin/env bash

# ============================================================
# Benchmark de escalabilidad por número de hilos.
#
# Evalúa desde 1 hilo hasta 2x el número de núcleos lógicos.
# Usa la mejor configuración encontrada:
# scheduler = dynamic
# chunk size = 1
# ============================================================

set -e

EXEC="./optimized_openmp_vec"
OUT_CSV="results/csv/thread_scaling.csv"
LOG_DIR="results/logs"

WIDTH=1920
HEIGHT=1080
MAX_ITER=500
BLUR_RADIUS=3
SCHEDULER="dynamic"
CHUNK=1
REPS=3

LOGICAL_CORES=$(nproc)
MAX_THREADS=$((LOGICAL_CORES * 2))

mkdir -p results/csv
mkdir -p results/logs
mkdir -p images

if [ ! -x "$EXEC" ]; then
    echo "Executable $EXEC not found."
    echo "Run ./scripts/build_vectorization.sh first."
    exit 1
fi

echo "Logical cores detected: $LOGICAL_CORES"
echo "Testing threads from 1 to $MAX_THREADS"
echo "CSV output: $OUT_CSV"

echo "width,height,max_iter,blur_radius,threads,scheduler,chunk,mandelbrot_time,blur_time,save_time,total_time,rep" > "$OUT_CSV"

for THREADS in $(seq 1 "$MAX_THREADS")
do
    for REP in $(seq 1 "$REPS")
    do
        PREFIX="images/thread_scaling_tmp"
        LOG_FILE="${LOG_DIR}/thread_scaling_${THREADS}_rep${REP}.log"

        echo "Running threads=$THREADS rep=$REP"

        $EXEC $WIDTH $HEIGHT $MAX_ITER $BLUR_RADIUS $THREADS $SCHEDULER $CHUNK $PREFIX \
            > "$LOG_FILE"

        LINE=$(awk '/CSV:/{getline; print}' "$LOG_FILE")
        echo "${LINE},${REP}" >> "$OUT_CSV"
    done
done

echo "Thread scaling benchmark completed."
echo "Results saved in $OUT_CSV"
