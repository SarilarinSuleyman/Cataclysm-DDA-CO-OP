#!/usr/bin/env python3
"""Summarise [coop_bench_clock] output (tests/coop_bench_test.cpp, P1-1).

Usage:
    tools/coop/clock_summary.py LOG [LOG ...]

Parses the text blocks the clock benchmark prints and emits one Markdown
table row per (run, fixture). Standard library only.
"""

import re
import sys

HEADER = re.compile(r"\[coop_bench_clock\] run=(\S+) fixture=(\S+) hours_per_day=(\S+) "
                    r"S=(\S+) T=(\d+) profile=(\S+)")
KV = re.compile(r"([A-Za-z_>0-9]+)=([-0-9.e]+)")


def parse(paths):
    rows = []
    for path in paths:
        current = None
        with open(path, errors="replace") as fh:
            for line in fh:
                m = HEADER.search(line)
                if m:
                    current = {
                        "run": m.group(1), "fixture": m.group(2),
                        "hours": float(m.group(3)), "S": float(m.group(4)),
                        "T": int(m.group(5)), "profile": m.group(6),
                    }
                    rows.append(current)
                    continue
                if current is not None and line.startswith("  "):
                    for key, value in KV.findall(line):
                        try:
                            current[key] = float(value)
                        except ValueError:
                            pass
    return rows


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 2
    rows = parse(argv[1:])
    print("| h/day | S | T | profile | fixture | turns | achieved S | drift % "
          "| compute p50 ms | p99 ms | max ms | budget ms | over budget | ticks "
          "| late >1 ms | late >10 ms | worst late ms | slips | slip ms |")
    print("|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|")
    for r in rows:
        turns = r.get("turns", 0)
        over = r.get("over_budget", 0)
        pct = 100.0 * over / turns if turns else 0.0
        print(f"| {r['hours']:g} | {r['S']:.3g} | {r['T']} | {r['profile']} | {r['fixture']} "
              f"| {turns:.0f} | {r.get('achieved_S', 0):.3f} | {r.get('drift_pct', 0):+.2f} "
              f"| {r.get('p50', 0) / 1000:.2f} | {r.get('p99', 0) / 1000:.2f} "
              f"| {r.get('max', 0) / 1000:.1f} | {r.get('budget_us', 0) / 1000:.1f} "
              f"| {over:.0f} ({pct:.1f}%) | {r.get('ticks', 0):.0f} "
              f"| {r.get('late>1ms', 0):.0f} | {r.get('late>10ms', 0):.0f} "
              f"| {r.get('worst_late_us', 0) / 1000:.1f} | {r.get('slips', 0):.0f} "
              f"| {r.get('slip_ms', 0):.0f} |")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
