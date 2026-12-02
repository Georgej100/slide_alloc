import matplotlib.pyplot as plt
import numpy as np
import sys


def load_allocator_file(filename):
    with open(filename, "r") as f:
        lines = f.readlines()

    # First line contains allocator name
    allocator = lines[0].strip()

    # Remaining lines: total_needed, RSS
    data = np.loadtxt(lines[1:], delimiter=",")
    data = np.atleast_2d(data)

    time = np.arange(len(data))

    return allocator, time, data


def plot_allocators(filenames):
    fig, axes = plt.subplots(2, 1, figsize=(14, 10), sharex=True)

    for filename in filenames:
        allocator, time, data = load_allocator_file(filename)

        total_needed = data[:, 0]
        rss = data[:, 1]
        #if filename == "salloc.txt":
            #rss -= 4687

        # Calculate memory overhead
        overhead = rss - total_needed

        # RSS graph
        axes[0].plot(time, rss, label=allocator)

        # Memory overhead graph
        axes[1].plot(time, overhead, label=allocator)

    # RSS
    axes[0].set_title("Memory used per allocator")
    axes[0].set_ylabel("RSS (KiB)")
    axes[0].grid(True)
    axes[0].legend()

    # Overhead
    axes[1].set_title("Allocator memory overhead")
    axes[1].set_ylabel("Overhead (KiB)")
    axes[1].set_xlabel("Time (seconds)")
    axes[1].grid(True)
    axes[1].legend()

    plt.tight_layout()
    plt.savefig("plot.png")
    plt.show()


if __name__ == "__main__":
    if len(sys.argv) < 2:
        print(f"Usage: python {sys.argv[0]} file1.txt file2.txt ...")
        sys.exit(1)

    plot_allocators(sys.argv[1:])