"""Verify each generated table against an independent recurrence and key screenshot values."""
import csv, math
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
SIZES = [1, 2, 4, 8, 16, 32, 64]
N = 64

def simulate(stages, size, overhead):
    available = [0.0] * stages
    work = 0.0
    for offset in range(0, N, size):
        samples = min(size, N - offset)
        previous = 0.0
        for i, cost in enumerate([2., 3., 1.5, 2.5][:stages]):
            duration = cost * samples + overhead
            previous = max(available[i], previous) + duration
            available[i] = previous
            work += duration
    t = available[-1]
    return {"SequentialTime": work, "PipelineTime": t, "CompletionTime": t,
            "Speedup": work / t, "Throughput": N / t,
            "Utilization": 100 * work / (stages * t),
            "IdleTime": stages * t - work, "Microbatches": math.ceil(N / size)}

def read(name):
    with (ROOT / "results" / name).open(newline="") as f:
        return list(csv.DictReader(f))

def verify(name, stages, overhead):
    rows = read(name)
    expected = {(s, m) for s in stages for m in SIZES}
    keys = {(int(r.get("Stages", stages[0])), int(r["MicrobatchSize"])) for r in rows}
    assert keys == expected and len(rows) == len(expected), (name, keys)
    for r in rows:
        s = int(r.get("Stages", stages[0]))
        m = int(r["MicrobatchSize"])
        for key, value in simulate(s, m, overhead).items():
            if key in r:
                # Original console libraries write CSVs with six significant digits.
                assert math.isclose(float(r[key]), value, rel_tol=7e-6, abs_tol=0.0001), (name, s, m, key, r[key], value)
    return rows

a = verify("optimization_results.csv", [3], 0)
b = verify("final_comparison.csv", [3], 0.8)
c = verify("stage_comparison.csv", [2, 3, 4], 0.8)
best0 = max(a, key=lambda r: float(r["Throughput"]))
best3 = max(b, key=lambda r: float(r["Throughput"]))
best = max(c, key=lambda r: float(r["Throughput"]))
peak = max(c, key=lambda r: float(r["Speedup"]))
assert (best0["MicrobatchSize"], float(best0["CompletionTime"])) == ("1", 195.5)
assert (best3["MicrobatchSize"], float(best3["PipelineTime"])) == ("4", 220.4)
assert (best["Stages"], best["MicrobatchSize"], float(best["PipelineTime"])) == ("2","4",213.6)
assert (peak["Stages"], peak["MicrobatchSize"], round(float(peak["Speedup"]),3)) == ("4","1",3.103)
assert round(float(best["Utilization"]),3)==80.899
assert round(float(best["Throughput"]),3)==0.300
print("PASS: all 7 + 7 + 21 rows agree with independent scheduling calculations.")
print("PASS: key optima, throughput, utilization and peak speedup match the recorded CMD results.")
