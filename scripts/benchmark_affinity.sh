#!/usr/bin/env bash

# ============================================================
# Benchmark de afinidad OpenMP.
#
# Evalúa el efecto de:
# - OMP_PROC_BIND
# - OMP_PLACES
#
# Usando la mejor configuración previa:
# - 10 hilos
# - scheduler dynamic
# - chunk 1
# ============================================================

set -e

EXEC="./optimized_openmp_vec"
OUT_CSV="results/csv/affinity_results.csv"
LOG_DIR="results/logs"

WIDTH=1920
HEIGHT=1080
MAX_ITER=500
BLUR_RADIUS=3
THREADS=10
SCHEDULER="dynamic"
CHUNK=1
REPS=5

mkdir -p results/csv
mkdir -p results/logs
mkdir -p images

if [ ! -x "$EXEC" ]; then
    echo "Executable $EXEC not found."
    echo "Run ./scripts/build_vectorization.sh first."
    exit 1
fi

echo "width,height,max_iter,blur_radius,threads,scheduler,chunk,mandelbrot_time,blur_time,save_time,total_time,affinity_mode,omp_proc_bind,omp_places,rep" > "$OUT_CSV"

run_case () {
    local MODE="$1"
    local PROC_BIND="$2"
    local PLACES="$3"

    for REP in $(seq 1 "$REPS")
    do
        PREFIX="images/affinity_tmp"
        LOG_FILE="${LOG_DIR}/affinity_${MODE}_rep${REP}.log"

        echo "Running mode=$MODE rep=$REP"

        if [ "$PROC_BIND" = "unset" ] && [ "$PLACES" = "unset" ]; then
            unset OMP_PROC_BIND
            unset OMP_PLACES

            $EXEC $WIDTH $HEIGHT $MAX_ITER $BLUR_RADIUS $THREADS $SCHEDULER $CHUNK $PREFIX \
                > "$LOG_FILE"
        else
            export OMP_PROC_BIND="$PROC_BIND"
            export OMP_PLACES="$PLACES"

            $EXEC $WIDTH $HEIGHT $MAX_ITER $BLUR_RADIUS $THREADS $SCHEDULER $CHUNK $PREFIX \
                > "$LOG_FILE"
        fi

        LINE=$(awk '/CSV:/{getline; print}' "$LOG_FILE")
        echo "${LINE},${MODE},${PROC_BIND},${PLACES},${REP}" >> "$OUT_CSV"
    done
}

echo "Running OpenMP affinity benchmark..."
echo "Output CSV: $OUT_CSV"

run_case "default" "unset" "unset"
run_case "bind_true_cores" "true" "cores"
run_case "bind_close_cores" "close" "cores"
run_case "bind_spread_cores" "spread" "cores"
run_case "bind_close_threads" "close" "threads"
run_case "bind_spread_threads" "spread" "threads"

unset OMP_PROC_BIND
unset OMP_PLACES

echo "Affinity benchmark completed."
echo "Results saved in $OUT_CSV"
