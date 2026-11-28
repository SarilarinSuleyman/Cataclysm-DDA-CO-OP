#!/usr/bin/env python3
"""Summarise co-op P1-0 benchmark CSVs (tests/coop_bench_test.cpp).

Usage:
    tools/coop/bench_summary.py DIR [DIR ...]

Reads every *.csv in the given directories (long format:
run,fixture,turn,metric,us) and prints Markdown tables:

1. Per fixture and run: wall and compute mean/p50/p95/p99/max (ms per turn).
2. Per fixture across runs: mean of run means and the run-to-run coefficient
   of variation (CV = stdev / mean of the per-run mean wall time).
3. Per fixture: the top phases by mean cost (ms per turn), pooled over runs.

Standard library only.
"""

import csv
import glob
import math
import os
import sys
from collections import defaultdict


def percentile(values, pct):
    """Nearest-rank percentile, matching the C++ harness."""
    if not values:
        return 0.0
    ordered = sorted(values)
    rank = math.ceil(pct / 100.0 * len(ordered))
    rank = min(max(rank, 1), len(ordered))
    return ordered[rank - 1]


def load(dirs):
    # data[fixture][run][metric] -> list of us values, one per turn
    data = defaultdict(lambda: defaultdict(lambda: defaultdict(list)))
    for d in dirs:
        for path in sorted(glob.glob(os.path.join(d, "*.csv"))):
            with open(path, newline="") as fh:
                for row in csv.DictReader(fh):
                    data[row["fixture"]][row["run"]][row["metric"]].append(
                        int(row["us"]))
    return data


def ms(us):
    return us / 1000.0


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 2
    data = load(argv[1:])
    if not data:
        print("no CSV files found")
        return 1

    print("## Per run (ms per turn)\n")
    print("| fixture | run | turns | wall mean | wall p50 | wall p95 | wall p99 "
          "| wall max | compute p50 | compute p99 |")
    print("|---|---|---|---|---|---|---|---|---|---|")
    for fixture in sorted(data):
        for run in sorted(data[fixture]):
            wall = data[fixture][run]["wall"]
            comp = data[fixture][run]["compute"]
            print(f"| {fixture} | {run} | {len(wall)} | {ms(sum(wall) / len(wall)):.2f} "
                  f"| {ms(percentile(wall, 50)):.2f} | {ms(percentile(wall, 95)):.2f} "
                  f"| {ms(percentile(wall, 99)):.2f} | {ms(max(wall)):.2f} "
                  f"| {ms(percentile(comp, 50)):.2f} | {ms(percentile(comp, 99)):.2f} |")

    print("\n## Across runs (run-to-run variance of mean wall time)\n")
    print("| fixture | runs | mean of means (ms) | stdev (ms) | CV % |")
    print("|---|---|---|---|---|")
    for fixture in sorted(data):
        means = [sum(r["wall"]) / len(r["wall"]) for r in data[fixture].values()]
        avg = sum(means) / len(means)
        sd = math.sqrt(sum((m - avg) ** 2 for m in means) / (len(means) - 1)) \
            if len(means) > 1 else 0.0
        cv = 100.0 * sd / avg if avg else 0.0
        print(f"| {fixture} | {len(means)} | {ms(avg):.2f} | {ms(sd):.3f} | {cv:.1f} |")

    print("\n## Top phases (mean ms per turn, pooled over runs)\n")
    for fixture in sorted(data):
        totals = defaultdict(int)
        turns = 0
        for run in data[fixture].values():
            turns += len(run["wall"])
            for metric, values in run.items():
                if metric.startswith("phase:"):
                    totals[metric[len("phase:"):]] += sum(values)
        top = sorted(totals.items(), key=lambda kv: kv[1], reverse=True)[:8]
        cells = ", ".join(f"{name} {ms(total / turns):.2f}" for name, total in top)
        print(f"- **{fixture}**: {cells}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
