# Proyecto Final - Programación Paralela y Concurrente

## Descripción

Este proyecto evalúa el rendimiento de una aplicación de cómputo intensivo usando C++ y OpenMP.

El programa realiza dos tareas principales:

1. Generación de una imagen del conjunto de Mandelbrot.
2. Aplicación de un filtro de convolución 2D pesado sobre la imagen generada.

## Estructura del proyecto

```text
src/
  sequential.cpp
  ai_baseline_openmp.cpp
  optimized_openmp.cpp

scripts/
  benchmark.sh
  plot_results.py

results/
  csv/
  graphs/
  logs/

report/
  prompts.txt
  methodology_notes.txt

images/