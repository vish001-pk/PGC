import csv

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

rows = {}
with open("results.csv", newline="", encoding="utf-8") as f:
    for row in csv.DictReader(f):
        try:
            rows[(row["mode"], int(row["batch_size"]))] = row
        except (ValueError, KeyError):
            continue

batch_sizes = sorted({bs for _, bs in rows})
def value(mode, bs, key):
    row = rows.get((mode, bs))
    try:
        return float(row[key]) if row else None
    except (ValueError, TypeError, KeyError):
        return None

print(f"{'Batch':>6} | {'Mode':>5} | {'Epoch time (s)':>14} | {'Peak mem (MB)':>13} | {'Accuracy':>9}")
print("-" * 65)
for bs in batch_sizes:
    for mode in ("FP32", "AMP"):
        r = rows.get((mode, bs))
        if r:
            print(f"{bs:>6} | {mode:>5} | {r['avg_epoch_s']:>14} | "
                  f"{r['peak_mem_mb']:>13} | {r['final_acc']:>8}%")

print("\nAMP compared with FP32:")
for bs in batch_sizes:
    t32, t_amp = value("FP32", bs, "avg_epoch_s"), value("AMP", bs, "avg_epoch_s")
    m32, m_amp = value("FP32", bs, "peak_mem_mb"), value("AMP", bs, "peak_mem_mb")
    a32, a_amp = value("FP32", bs, "final_acc"), value("AMP", bs, "final_acc")
    if t32 and t_amp and m32 and m_amp and a32 is not None and a_amp is not None:
        print(f"batch {bs}: speed-up={t32/t_amp:.2f}x, "
              f"memory saved={100*(1-m_amp/m32):.1f}%, accuracy difference={a_amp-a32:+.2f} points")

for mode in ("FP32", "AMP"):
    fit = [bs for bs in batch_sizes if (value(mode, bs, "avg_epoch_s") or 0) > 0]
    print(f"Largest tested batch ({mode}): {max(fit) if fit else 'none'}")

fig, axes = plt.subplots(1, 2, figsize=(10, 4))
width = 0.38
for ax, key, title in ((axes[0], "avg_epoch_s", "Time per epoch (s)"),
                       (axes[1], "peak_mem_mb", "Peak GPU memory (MB)")):
    for offset, mode in enumerate(("FP32", "AMP")):
        vals = [value(mode, bs, key) or 0 for bs in batch_sizes]
        ax.bar([i + offset * width for i in range(len(batch_sizes))], vals,
               width, label=mode)
    ax.set_xticks([i + width / 2 for i in range(len(batch_sizes))])
    ax.set_xticklabels(batch_sizes)
    ax.set_xlabel("Batch size")
    ax.set_title(title)
    ax.legend()
plt.tight_layout()
plt.savefig("comparison.png", dpi=150)
print("Saved chart: comparison.png")
