import os
import pandas as pd
import matplotlib.pyplot as plt

CSV_PATH = "results/csv/thread_scaling.csv"
GRAPH_DIR = "results/graphs"

os.makedirs(GRAPH_DIR, exist_ok=True)

df = pd.read_csv(CSV_PATH)

summary = (
    df.groupby("threads", as_index=False)
      .agg(
          avg_total_time=("total_time", "mean"),
          avg_mandelbrot_time=("mandelbrot_time", "mean"),
          avg_blur_time=("blur_time", "mean"),
          min_total_time=("total_time", "min")
      )
      .sort_values("threads")
)

t1 = summary.loc[summary["threads"] == 1, "avg_total_time"].iloc[0]
summary["speedup"] = t1 / summary["avg_total_time"]

summary.to_csv("results/csv/thread_scaling_summary.csv", index=False)

# ------------------------------------------------------------
# Graph 1: Execution time vs threads
# ------------------------------------------------------------
plt.figure(figsize=(10, 6))
plt.plot(summary["threads"], summary["avg_total_time"], marker="o", label="Total time")
plt.plot(summary["threads"], summary["avg_mandelbrot_time"], marker="o", label="Mandelbrot")
plt.plot(summary["threads"], summary["avg_blur_time"], marker="o", label="Convolution")
plt.xlabel("Number of threads")
plt.ylabel("Average execution time (seconds)")
plt.title("Execution Time vs Number of Threads")
plt.grid(True)
plt.legend()
plt.tight_layout()
plt.savefig("results/graphs/time_vs_threads.png", dpi=200)
plt.close()

# ------------------------------------------------------------
# Graph 2: Speedup vs threads
# ------------------------------------------------------------
plt.figure(figsize=(10, 6))
plt.plot(summary["threads"], summary["speedup"], marker="o", label="Measured speedup")
plt.plot(summary["threads"], summary["threads"], linestyle="--", label="Ideal linear speedup")
plt.xlabel("Number of threads")
plt.ylabel("Speedup")
plt.title("Speedup vs Number of Threads")
plt.grid(True)
plt.legend()
plt.tight_layout()
plt.savefig("results/graphs/speedup_vs_threads.png", dpi=200)
plt.close()

best = summary.loc[summary["speedup"].idxmax()]

print("Graphs generated:")
print("results/graphs/time_vs_threads.png")
print("results/graphs/speedup_vs_threads.png")
print()
print("Best speedup configuration:")
print(best.to_string())
print()
print("Summary saved:")
print("results/csv/thread_scaling_summary.csv")