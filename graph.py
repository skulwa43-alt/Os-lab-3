import matplotlib.pyplot as plt

# Data
threads = [1, 2, 4, 8, 12, 16]

win32_time = [7.266652, 3.640925, 1.71614, 1.146012, 1.14075, 1.176599]
openmp_time = [0.094, 0.05, 0.025, 0.018, 0.017, 0.013]

# Speedup calculation
win32_speedup = [win32_time[0] / t for t in win32_time]
openmp_speedup = [openmp_time[0] / t for t in openmp_time]

# Best thread counts
best_win32_index = win32_time.index(min(win32_time))
best_openmp_index = openmp_time.index(min(openmp_time))

best_win32_threads = threads[best_win32_index]
best_openmp_threads = threads[best_openmp_index]

best_win32_time = win32_time[best_win32_index]
best_openmp_time = openmp_time[best_openmp_index]

print("Best Win32 result:")
print(f"Threads = {best_win32_threads}, Time = {best_win32_time:.6f} sec")

print("Best OpenMP result:")
print(f"Threads = {best_openmp_threads}, Time = {best_openmp_time:.6f} sec")

# -----------------------------
# Graph 1: Execution Time
# -----------------------------
plt.figure(figsize=(10, 6))
plt.plot(threads, win32_time, marker='o', label='Win32 API')
plt.plot(threads, openmp_time, marker='s', label='OpenMP')
plt.xlabel('Number of Threads')
plt.ylabel('Execution Time (seconds)')
plt.title('Execution Time vs Number of Threads')
plt.xticks(threads)
plt.grid(True)
plt.legend()
plt.tight_layout()
plt.show()

# -----------------------------
# Graph 2: Speedup
# -----------------------------
plt.figure(figsize=(10, 6))
plt.plot(threads, win32_speedup, marker='o', label='Win32 API')
plt.plot(threads, openmp_speedup, marker='s', label='OpenMP')
plt.xlabel('Number of Threads')
plt.ylabel('Speedup')
plt.title('Speedup vs Number of Threads')
plt.xticks(threads)
plt.grid(True)
plt.legend()
plt.tight_layout()
plt.show()