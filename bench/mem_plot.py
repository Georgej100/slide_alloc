
import matplotlib.pyplot as plt
import numpy as np
import sys


def load_allocator_file(filename):
    with open(filename, "r") as f:
        lines = f.readlines()

    # First line contains allocator name
    allocator = lines[0].strip()

    # Remaining lines:
    # memory_needed, RSS, fragmentation
    data = np.loadtxt(lines[1:], delimiter=",")
    data = np.atleast_2d(data)

    time = np.arange(len(data))

    return allocator, time, data


def plot_allocators(filenames):
    fig, axes = plt.subplots(3, 1, figsize=(14, 13), sharex=True)

    for filename in filenames:
        allocator, time, data = load_allocator_file(filename)

        memory_needed = data[:, 0]
        rss = data[:, 1]
        fragmentation = data[:, 2]

        # Calculate memory overhead
        overhead = rss - memory_needed

        # RSS graph
        axes[0].plot(time, rss, label=allocator)

        # Fragmentation graph
        axes[1].plot(time, fragmentation, label=allocator)

        # Memory overhead graph
        axes[2].plot(time, overhead, label=allocator)

    # RSS
    axes[0].set_title("RSS Comparison Between Allocators")
    axes[0].set_ylabel("RSS (KiB)")
    axes[0].grid(True)
    axes[0].legend()

    # Fragmentation
    axes[1].set_title("Memory Fragmentation Comparison")
    axes[1].set_ylabel("Fragmentation (%)")
    axes[1].grid(True)
    axes[1].legend()

    # Overhead
    axes[2].set_title("Allocator Memory Overhead")
    axes[2].set_ylabel("Overhead (KiB)")
    axes[2].set_xlabel("Time (seconds)")
    axes[2].grid(True)
    axes[2].legend()

    plt.tight_layout()
    plt.savefig("plot.png")


if __name__ == "__main__":
    if len(sys.argv) < 2:
        print(f"Usage: python {sys.argv[0]} file1.txt file2.txt ...")
        sys.exit(1)

    plot_allocators(sys.argv[1:])
