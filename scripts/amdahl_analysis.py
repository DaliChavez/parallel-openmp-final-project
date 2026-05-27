import os
import pandas as pd
import matplotlib.pyplot as plt

CSV_PATH = "results/csv/thread_scaling_summary.csv"
OUT_TXT = "results/csv/amdahl_analysis.txt"
GRAPH_DIR = "results/graphs"
GRAPH_PATH = "results/graphs/amdahl_analysis.png"

os.makedirs(GRAPH_DIR, exist_ok=True)

df = pd.read_csv(CSV_PATH)
df = df.sort_values("threads")

# Base time with 1 thread
t1 = df.loc[df["threads"] == 1, "avg_total_time"].iloc[0]

# Best measured speedup
best_row = df.loc[df["speedup"].idxmax()]
best_threads = int(best_row["threads"])
best_speedup = float(best_row["speedup"])
best_time = float(best_row["avg_total_time"])

# First degradation point after best speedup
after_best = df[df["threads"] > best_threads]

if not after_best.empty:
    degradation_row = after_best.iloc[0]
    degradation_threads = int(degradation_row["threads"])
    degradation_speedup = float(degradation_row["speedup"])
    degradation_time = float(degradation_row["avg_total_time"])
else:
    degradation_row = None
    degradation_threads = None
    degradation_speedup = None
    degradation_time = None

# Estimate parallel fraction P using Amdahl:
# S(N) = 1 / ((1 - P) + P / N)
# Solve for P:
# P = (1 - 1/S) / (1 - 1/N)
N = best_threads
S = best_speedup

parallel_fraction = (1 - (1 / S)) / (1 - (1 / N))
serial_fraction = 1 - parallel_fraction

# Theoretical maximum speedup as N approaches infinity:
# Smax = 1 / serial_fraction
if serial_fraction > 0:
    amdahl_limit = 1 / serial_fraction
else:
    amdahl_limit = float("inf")

# Create Amdahl curve using estimated P
df["amdahl_estimated_speedup"] = 1 / (
    (1 - parallel_fraction) + (parallel_fraction / df["threads"])
)

# Save text report
with open(OUT_TXT, "w", encoding="utf-8") as f:
    f.write("Amdahl Analysis\n")
    f.write("================\n\n")
    f.write(f"Base time with 1 thread: {t1:.6f} s\n")
    f.write(f"Best measured speedup: {best_speedup:.6f}x\n")
    f.write(f"Best thread count: {best_threads}\n")
    f.write(f"Best average total time: {best_time:.6f} s\n\n")

    if degradation_row is not None:
        f.write("First degradation point after best result:\n")
        f.write(f"Threads: {degradation_threads}\n")
        f.write(f"Average total time: {degradation_time:.6f} s\n")
        f.write(f"Speedup: {degradation_speedup:.6f}x\n\n")
    else:
        f.write("No degradation point detected after the best result.\n\n")

    f.write("Estimated Amdahl parameters:\n")
    f.write(f"Estimated parallel fraction P: {parallel_fraction:.6f}\n")
    f.write(f"Estimated serial fraction 1-P: {serial_fraction:.6f}\n")
    f.write(f"Theoretical Amdahl speedup limit: {amdahl_limit:.6f}x\n\n")

    f.write("Interpretation:\n")
    f.write(
        "The measured speedup does not grow linearly because part of the program "
        "remains serial and because parallel execution introduces overhead. "
        "After the best thread count, additional threads increase scheduling, "
        "memory, synchronization, and operating-system overhead, so performance "
        "stops improving and may degrade.\n"
    )

print("Amdahl analysis generated:")
print(OUT_TXT)
print()
print("Key results:")
print(f"Base time with 1 thread: {t1:.6f} s")
print(f"Best speedup: {best_speedup:.6f}x at {best_threads} threads")
print(f"Best average total time: {best_time:.6f} s")

if degradation_row is not None:
    print(
        f"First degradation point after best result: "
        f"{degradation_threads} threads, "
        f"{degradation_time:.6f} s, "
        f"speedup {degradation_speedup:.6f}x"
    )

print(f"Estimated parallel fraction: {parallel_fraction:.6f}")
print(f"Estimated serial fraction: {serial_fraction:.6f}")
print(f"Estimated Amdahl speedup limit: {amdahl_limit:.6f}x")

# Graph
plt.figure(figsize=(10, 6))
plt.plot(df["threads"], df["speedup"], marker="o", label="Measured speedup")
plt.plot(
    df["threads"],
    df["amdahl_estimated_speedup"],
    marker="x",
    linestyle="--",
    label="Estimated Amdahl curve"
)

plt.axvline(
    x=best_threads,
    linestyle=":",
    label=f"Best speedup at {best_threads} threads"
)

if degradation_row is not None:
    plt.axvline(
        x=degradation_threads,
        linestyle=":",
        label=f"First degradation at {degradation_threads} threads"
    )

plt.xlabel("Number of threads")
plt.ylabel("Speedup")
plt.title("Measured Speedup vs Estimated Amdahl Limit")
plt.grid(True)
plt.legend()
plt.tight_layout()
plt.savefig(GRAPH_PATH, dpi=200)
plt.close()

print()
print(f"Graph generated: {GRAPH_PATH}")
