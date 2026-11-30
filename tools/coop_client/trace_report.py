#!/usr/bin/env python3
"""Summarise a co-op host trace and a client trace (CATA_COOP_TRACE).

Both processes must run on the same computer (shared monotonic clock).

Usage: trace_report.py HOST_TRACE CLIENT_TRACE [--slot N]

Per client input (sequence number) it reports, in milliseconds:
  key -> send            client: key read until the input is sent
  send -> host receive   network and the host's polling
  receive -> execute     waiting on the host (moves / action cost, queue)
  execute -> result sent host: result leaves
  result sent -> client  network and the client's polling
  client -> position     client applies the new position
  position -> drawn      client draws the screen
  key -> drawn           the whole pipeline
It also lists dropped key repeats, refused inputs, the game-turn change
times on both screens (clock difference) and monster mismatches.
"""
import sys
from collections import defaultdict


def load(path):
    events = []
    with open(path) as f:
        for line in f:
            parts = line.split()
            if len(parts) < 2:
                continue
            events.append((int(parts[0]), parts[1], [int(v) for v in parts[2:]]))
    return events


def ms(a, b):
    return (b - a) / 1e6


def stats(values):
    if not values:
        return "n/a"
    v = sorted(values)
    mid = v[len(v) // 2]
    return "median %7.1f  min %7.1f  max %7.1f  (n=%d)" % (mid, v[0], v[-1], len(v))


def main():
    if len(sys.argv) < 3:
        print(__doc__)
        return 2
    host = load(sys.argv[1])
    client = load(sys.argv[2])
    slot = 2
    if "--slot" in sys.argv:
        slot = int(sys.argv[sys.argv.index("--slot") + 1])

    key_t = []
    send = {}
    drops = []
    for t, e, v in client:
        if e == "c_key":
            key_t.append(t)
        elif e == "c_send":
            send[v[0]] = t
        elif e == "c_drop":
            drops.append(v[0])
    # The key event that led to each send is the last key before it.
    key_of = {}
    for seq, t in send.items():
        before = [k for k in key_t if k <= t]
        if before:
            key_of[seq] = before[-1]
    recv, exe, done, res_sent = {}, {}, {}, {}
    pos_after = {}
    answers = defaultdict(list)
    for t, e, v in host:
        if not v or v[0] != slot:
            continue
        if e == "h_recv":
            recv.setdefault(v[1], t)
        elif e == "h_exec":
            exe.setdefault(v[1], t)
        elif e == "h_done":
            done.setdefault(v[1], t)
            pos_after[v[1]] = v[4]
        elif e == "h_result":
            res_sent.setdefault(v[1], t)
        elif e == "h_answer":
            answers[v[1]].append((v[2], v[3]))
    c_res = {}
    for t, e, v in client:
        if e == "c_result":
            c_res.setdefault(v[0], t)
    c_pos = [(t, v[0]) for t, e, v in client if e == "c_pos"]
    drawn = [t for t, e, v in client if e == "c_drawn"]

    stages = defaultdict(list)
    for seq in sorted(send):
        if seq not in exe or seq not in done:
            continue
        k = key_of.get(seq, send[seq])
        stages["key -> send"].append(ms(k, send[seq]))
        if seq in recv:
            stages["send -> host receive"].append(ms(send[seq], recv[seq]))
            stages["receive -> execute"].append(ms(recv[seq], exe[seq]))
        if seq in res_sent:
            stages["execute -> result sent"].append(ms(exe[seq], res_sent[seq]))
            if seq in c_res:
                stages["result sent -> client"].append(ms(res_sent[seq], c_res[seq]))
        target = pos_after.get(seq)
        p = [t for t, xy in c_pos if xy == target and t >= exe[seq]]
        if p:
            stages["execute -> client position"].append(ms(exe[seq], p[0]))
            d = [t for t in drawn if t >= p[0]]
            if d:
                stages["position -> drawn"].append(ms(p[0], d[0]))
                stages["key -> drawn (total)"].append(ms(k, d[0]))
    print("Per input (ms), slot %d:" % slot)
    for name in ["key -> send", "send -> host receive", "receive -> execute",
                 "execute -> result sent", "result sent -> client",
                 "execute -> client position", "position -> drawn",
                 "key -> drawn (total)"]:
        print("  %-28s %s" % (name, stats(stages[name])))
    print("Inputs sent: %d, executed: %d, key repeats dropped by the client: %d, "
          "dropped while paused: %d" % (len(send), len(exe), drops.count(1), drops.count(2)))
    refused = defaultdict(int)
    for seq, lst in answers.items():
        for st, rs in lst:
            refused[(st, rs)] += 1
    if refused:
        print("Host answers other than executed (status, reason): %s" % dict(refused))

    # Clock: when each screen first shows a game turn.
    def first_draw(events, name):
        out = {}
        for t, e, v in events:
            if e == name and v[0] not in out:
                out[v[0]] = t
        return out
    hd = first_draw(host, "draw")
    cd = first_draw(client, "c_drawn")
    diffs = [ms(hd[turn], cd[turn]) for turn in hd if turn in cd]
    print("Clock: client shows a new game turn after the host by: %s" % stats(diffs))
    turn_t = first_draw(host, "h_turn")
    st_t = first_draw(client, "c_state")
    d2 = [ms(turn_t[turn], st_t[turn]) for turn in turn_t if turn in st_t]
    print("Clock: host turn start -> client receives that turn: %s" % stats(d2))
    d3 = [ms(turn_t[turn], hd[turn]) for turn in turn_t if turn in hd]
    print("Clock: host turn start -> host screen shows it: %s" % stats(d3))
    bad = [v for t, e, v in client if e == "c_mon_bad"]
    print("Monster mirrors not at the host's position after a state: %d" % len(bad))
    return 0


if __name__ == "__main__":
    sys.exit(main())
