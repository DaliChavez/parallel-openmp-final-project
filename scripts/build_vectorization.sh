#!/usr/bin/env bash

set -e

mkdir -p results/logs

echo "Compiling with vectorization report..."

g++ -O3 -march=native -std=c++17 -fopenmp \
    -fopt-info-vec-optimized=results/logs/vectorization_optimized.log \
    -fopt-info-vec-missed=results/logs/vectorization_missed.log \
    src/optimized_openmp.cpp \
    -o optimized_openmp_vec \
    2> results/logs/vectorization_build_stderr.log

echo "Build completed."
echo "Executable: optimized_openmp_vec"
echo "Optimized vectorization report: results/logs/vectorization_optimized.log"
echo "Missed vectorization report: results/logs/vectorization_missed.log"
echo

echo "Confirmed vectorized loops:"
cat results/logs/vectorization_optimized.log || true