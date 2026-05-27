import os
import pandas as pd
import matplotlib.pyplot as plt

CSV_PATH = "results/csv/affinity_results.csv"
SUMMARY_PATH = "results/csv/affinity_summary.csv"
GRAPH_DIR = "results/graphs"
GRAPH_PATH = "results/graphs/affinity_comparison.png"

os.makedirs(GRAPH_DIR, exist_ok=True)

df = pd.read_csv(CSV_PATH)

summary = (
    df.groupby(["affinity_mode", "omp_proc_bind", "omp_places"], as_index=False)
      .agg(
          avg_total_time=("total_time", "mean"),
          min_total_time=("total_time", "min"),
          avg_mandelbrot_time=("mandelbrot_time", "mean"),
          avg_blur_time=("blur_time", "mean"),
      )
      .sort_values("avg_total_time")
)

summary.to_csv(SUMMARY_PATH, index=False)

best = summary.iloc[0]

default_row = summary[summary["affinity_mode"] == "default"].iloc[0]
default_time = default_row["avg_total_time"]
best_time = best["avg_total_time"]

improvement = ((default_time - best_time) / default_time) * 100

print("Affinity summary:")
print(summary.to_string(index=False))
print()
print("Best affinity configuration:")
print(best.to_string())
print()
print(f"Default average total time: {default_time:.6f} s")
print(f"Best average total time: {best_time:.6f} s")
print(f"Improvement vs default: {improvement:.2f}%")
print()
print(f"Summary saved: {SUMMARY_PATH}")

plt.figure(figsize=(11, 6))
plt.bar(summary["affinity_mode"], summary["avg_total_time"])
plt.xlabel("Affinity mode")
plt.ylabel("Average total time (seconds)")
plt.title("OpenMP Affinity Comparison")
plt.xticks(rotation=30, ha="right")
plt.grid(axis="y")
plt.tight_layout()
plt.savefig(GRAPH_PATH, dpi=200)
plt.close()

print(f"Graph generated: {GRAPH_PATH}")
