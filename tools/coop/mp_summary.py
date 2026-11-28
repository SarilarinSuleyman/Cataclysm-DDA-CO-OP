#!/usr/bin/env python3
"""Summarise [coop_bench_mp] output (tests/coop_bench_test.cpp, P1-2).

Usage:
    tools/coop/mp_summary.py [--by-scene] LOG [LOG ...]

Prints one Markdown row per (scene, players, hours/day, AI model) with turn
cost, tick cost, budget overruns, catch-ups, slips, per-player cost, memory
and world counts. Times in ms. Standard library only.
"""

import re
import sys

HEADER = re.compile(r"\[coop_bench_mp\] scene=(\S+) players=(\d+) hours_per_day=(\S+) "
                    r"world_S=(\S+) ai=(\S+) T=(\d+)")
KV = re.compile(r"([A-Za-z_>0-9]+)=([-0-9.e]+)")


def parse(paths):
    rows = []
    for path in paths:
        cur = None
        with open(path, errors="replace") as fh:
            for line in fh:
                m = HEADER.search(line)
                if m:
                    cur = {"scene": m.group(1), "players": int(m.group(2)),
                           "hours": float(m.group(3)), "ai": m.group(5)}
                    rows.append(cur)
                    continue
                if cur is None or not line.startswith("  "):
                    continue
                prefix = line.split()[0].split("=")[0] if line.split() else ""
                parts = [(prefix, line)]
                if prefix == "counts_before" and "counts_after" in line:
                    before, after = line.split("counts_after", 1)
                    parts = [("counts_before", before), ("counts_after", after)]
                for pre, text in parts:
                    for key, value in KV.findall(text):
                        try:
                            cur[pre + "." + key] = float(value)
                        except ValueError:
                            pass
    return rows


def g(r, k):
    return r.get(k, 0.0)


def main(argv):
    args = [a for a in argv[1:] if not a.startswith("--")]
    if not args:
        print(__doc__)
        return 2
    rows = parse(args)
    rows.sort(key=lambda r: (r["scene"], r["ai"], -r["hours"], r["players"]))
    print("| scene | AI | h/day | players | turns | turn mean | turn p99 | turn max "
          "| world-only mean | tick mean | tick p99 | tick max | ticks >100ms "
          "| catch-up ticks | late >10ms | worst late | slips | player ms/turn "
          "| per extra player | RSS MB | monsters | NPCs | vehicles |")
    print("|" + "---|" * 23)
    for r in rows:
        turns = g(r, "action_turns.action_turns")
        print(f"| {r['scene']} | {r['ai']} | {r['hours']:g} | {r['players']} | {turns:.0f} "
              f"| {g(r, 'turn_cpu_us.mean') / 1000:.1f} | {g(r, 'turn_cpu_us.p99') / 1000:.1f} "
              f"| {g(r, 'turn_cpu_us.max') / 1000:.1f} "
              f"| {g(r, 'world_only_us_per_action_turn.mean') / 1000:.1f} "
              f"| {g(r, 'tick_us.mean') / 1000:.2f} | {g(r, 'tick_us.p99') / 1000:.1f} "
              f"| {g(r, 'tick_us.max') / 1000:.1f} | {g(r, 'tick_us.over_tick_budget'):.0f} "
              f"| {g(r, 'catchup_ticks.catchup_ticks'):.0f} | {g(r, 'catchup_ticks.late_over_10ms'):.0f} "
              f"| {g(r, 'catchup_ticks.worst_late_us') / 1000:.1f} | {g(r, 'catchup_ticks.slips'):.0f} "
              f"| {g(r, 'player_cpu_us_per_turn.total') / 1000:.2f} "
              f"| {g(r, 'player_cpu_us_per_turn.per_extra_player') / 1000:.2f} "
              f"| {g(r, 'rss_kb.after') / 1024:.0f} "
              f"| {g(r, 'counts_before.monsters'):.0f}->{g(r, 'counts_after.monsters'):.0f} "
              f"| {g(r, 'counts_before.npcs'):.0f} | {g(r, 'counts_before.vehicles'):.0f} |")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
