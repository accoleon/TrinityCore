#!/usr/bin/env python3
"""Item 955: replay the `rtrace` samples through candidate time-to-kill estimators.

Usage: python3 -I sim.py <bot> <Bots.log> [...]
Only fights whose every attacker has an `rtrace kill` line are scored. Per estimator: the worst ratio
projected / measured remaining kill time per fight, over points with measured remaining >= 2 s.
"""
import math
import re
import sys

S = re.compile(r"Bot '(\w+)' rtrace ms=(\d+) t=(\d+) dealt=(\d+) taken=(-?\d+) bothp=(\d+) .*enemies=\[([^\]]*)\]")
E = re.compile(r"Bot '(\w+)' rtrace end ms=(\d+)")
K = re.compile(r"Bot '(\w+)' rtrace kill ms=(\d+) .*guid=(\d+)")


def fights(bot, files):
    cur, kills, out = [], {}, []
    for f in files:
        for line in open(f, errors="replace"):
            m = S.search(line)
            if m and m.group(1) == bot:
                hp = {e.split(":")[0]: int(e.split(":")[1]) for e in m.group(7).split(",") if e}
                cur.append((int(m.group(2)), int(m.group(4)), hp))
                continue
            m = K.search(line)
            if m and m.group(1) == bot:
                kills[m.group(3)] = int(m.group(2))
                continue
            m = E.search(line)
            if m and m.group(1) == bot and cur:
                guids = set(g for s in cur for g in s[2])
                if guids and all(g in kills and kills[g] >= cur[0][0] for g in guids):
                    out.append((cur, max(kills[g] for g in guids), len(guids)))
                cur = []
    return out


def est_window(samples, i, window=5000, min_span=3000):
    j = i
    while j > 0 and samples[i][0] - samples[j - 1][0] <= window:
        j -= 1
    span = samples[i][0] - samples[j][0]
    if span < min_span:
        return None
    r = (samples[i][1] - samples[j][1]) / (span / 1000)
    return r


def est_since_first(samples, i, min_span=3000):
    # the clock starts at the last sample before the first damage
    k = next((x for x in range(len(samples)) if samples[x][1] > 0), None)
    if k is None or k > i:
        return None
    t0 = samples[max(k - 1, 0)][0]
    span = samples[i][0] - t0
    if span < min_span:
        return None
    return samples[i][1] / (span / 1000)


def est_excl_first(samples, i, min_span=3000):
    # the clock starts at the first damage sample; the first hit's damage is not counted
    k = next((x for x in range(len(samples)) if samples[x][1] > 0), None)
    if k is None or k > i:
        return None
    span = samples[i][0] - samples[k][0]
    if span < min_span:
        return None
    return (samples[i][1] - samples[k][1]) / (span / 1000)


def est_mid(samples, i, min_span=3000):
    a, b = est_since_first(samples, i, min_span), est_excl_first(samples, i, min_span)
    return (a + b) / 2 if a and b else (a or b)


def main(argv):
    bot, files = argv[0], argv[1:]
    fs = fights(bot, files)
    ests = {"window5s (current)": est_window, "since first damage": est_since_first,
            "excl first hit": est_excl_first, "mean of both": est_mid}
    print("fight\tattackers\tlast_kill_s\t" + "\t".join(f"{n} worst\t{n} n" for n in ests))
    for fi, (samples, last, n) in enumerate(fs, 1):
        row = [str(fi), str(n), f"{(last - samples[0][0]) / 1000:.1f}"]
        for name, fn in ests.items():
            worst, cnt = None, 0
            for i, (ms, dealt, hp) in enumerate(samples):
                rem = (last - ms) / 1000
                if rem < 2.0:
                    continue
                r = fn(samples, i)
                if not r:
                    continue
                ttk = sum(hp.values()) / r
                ratio = ttk / rem
                cnt += 1
                if worst is None or abs(math.log(ratio)) > abs(math.log(worst)):
                    worst = ratio
            row += [f"{worst:.2f}" if worst else "-", str(cnt)]
        print("\t".join(row))


if __name__ == "__main__":
    main(sys.argv[1:])
