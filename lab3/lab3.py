import math
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import pandas as pd

COLORS = {"bubble": "tab:red", "comb": "tab:blue", "heap": "tab:green"}
NAMES = {"bubble": "Пузырьковая сортировка", "comb": "Сортировка расчёской", "heap": "Пирамидальная сортировка"}
NS = [1000, 2000, 3000, 4000, 5000, 6000, 7000, 8000, 9000, 10000, 25000, 50000]

df = pd.read_csv("sorting_results.csv", encoding="utf-8-sig").drop_duplicates(
    subset=["сортировка", "длина", "тип"], keep="first")

def plot(case, column, ylabel, filename):
    plt.figure(figsize=(7, 4.5))
    for name, group in df[df["тип"] == case].groupby("сортировка"):
        group = group.sort_values("длина")
        plt.plot(group["длина"], group[column], "o-", color=COLORS.get(name), label=NAMES.get(name, name))
    if case == "случайный":
        if column == "количество сравнений":
            plt.plot(NS, [n * (n - 1) / 2 for n in NS], "--", color="gray", label=r"теория: $n\,(n-1)/2$")
            plt.plot(NS, [2 * n * math.log2(n) for n in NS], ":", color="black", label=r"теория: $2n\,\log_2 n$")
        else:
            plt.plot(NS, [3 * n * (n - 1) / 4 for n in NS], "--", color="gray", label=r"теория: $3n\,(n-1)/4$")
            plt.plot(NS, [3 * n * math.log2(n) for n in NS], ":", color="black", label=r"теория: $3n\,\log_2 n$")
    elif case == "отсортированный":
        if column == "количество сравнений":
            plt.plot(NS, [(n - 1) for n in NS], "--", color="gray", label=r"теория: $n-1$")
            plt.plot(NS, [2 * n * math.log2(n) for n in NS], ":", color="black", label=r"теория: $2n\,\log_2 n$")
        else:
            plt.plot(NS, [3 * n * math.log2(n) for n in NS], ":", color="black", label=r"теория: $3n\,\log_2 n$")
    else:
        if column == "количество сравнений":
            plt.plot(NS, [n * (n - 1) / 2 for n in NS], "--", color="gray", label=r"теория: $n\,(n-1)/2$")
            plt.plot(NS, [2 * n * math.log2(n) for n in NS], ":", color="black", label=r"теория: $2n\,\log_2 n$")
        else:
            plt.plot(NS, [3 * n * (n - 1) / 2 for n in NS], "--", color="gray", label=r"теория: $3n\,(n-1)/2$")
            plt.plot(NS, [3 * n * math.log2(n) for n in NS], ":", color="black", label=r"теория: $3n\,\log_2 n$")
    plt.xscale("log"); plt.yscale("log")
    plt.xlabel("длина списка n"); plt.ylabel(ylabel)
    plt.title(f"{ylabel} (тип: {case})")
    plt.grid(True, which="both", alpha=0.3); plt.legend(); plt.tight_layout()
    plt.savefig(filename, dpi=150); plt.close()

plot("случайный", "количество сравнений", "сравнения", "cmp_random.png")
plot("случайный", "количество копирований", "копирования", "copies_random.png")
plot("отсортированный", "количество сравнений", "сравнения", "cmp_sorted.png")
plot("отсортированный", "количество копирований", "копирования", "copies_sorted.png")
plot("обратный", "количество сравнений", "сравнения", "cmp_reversed.png")
plot("обратный", "количество копирований", "копирования", "copies_reversed.png")
