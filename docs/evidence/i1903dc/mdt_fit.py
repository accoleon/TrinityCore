#!/usr/bin/env python3
"""Mythic Dungeon Tools' Den of Nalorakk clones in world coordinates: a similarity transform (scale, rotation, shift) fitted
from the three bosses, refined by matching every clone to the nearest world spawn of its entry (5 rounds), then each Spirit of
Hunger 245855 clone's pack (g), its world point and the nearest Spirit spawn with distance. MDT positions carry 7-19 yd error.

Usage: mdt_fit.py SPAWNS.tsv   (guid id x y, the slice's creature rows of map 2825)"""
import math
import re
import sys

import numpy as np

LUA = "/home/accoleon/wowmidnight/client/_retail_/Interface/AddOns/MythicDungeonTools/Midnight/DenOfNalorakk.lua"
src = open(LUA).read()
body = src[src.index("MDT.dungeonEnemies"):]
clones = []  # (entry, idx, x, y, g)
for m in re.finditer(r'\["id"\] = (\d+),', body):
    entry = int(m.group(1))
    nxt = body.find('["id"] =', m.end())
    seg = body[m.end(): nxt if nxt > 0 else len(body)]
    c = seg.find('["clones"]')
    if c < 0:
        continue
    for cm in re.finditer(r'\[(\d+)\] = \{\s*\["x"\] = ([-\d.]+),\s*\["y"\] = ([-\d.]+),(.*?)\}', seg[c:], re.S):
        g = re.search(r'\["g"\] = (\d+)', cm.group(4))
        clones.append((entry, int(cm.group(1)), float(cm.group(2)), float(cm.group(3)), int(g.group(1)) if g else None))
spawns = {}
for line in open(sys.argv[1]).read().splitlines()[1:]:
    guid, e, x, y = line.split("\t")
    spawns.setdefault(int(e), []).append((guid, float(x), float(y)))


def fit(P, Q):
    P, Q = np.array(P), np.array(Q)
    pc, qc = P.mean(0), Q.mean(0)
    A, B = P - pc, Q - qc
    U, S, Vt = np.linalg.svd(A.T @ B)
    R = (U @ Vt).T
    if np.linalg.det(R) < 0:
        Vt[-1] *= -1
        R = (U @ Vt).T
    s = S.sum() / (A ** 2).sum()
    return lambda p: s * (R @ (np.array(p) - pc)) + qc


seeds = [e for e in spawns if len(spawns[e]) == 1 and sum(c[0] == e for c in clones) == 1]
P = [next((c[2], c[3]) for c in clones if c[0] == e) for e in seeds]
Q = [spawns[e][0][1:] for e in seeds]
# RANSAC over the one-clone/one-spawn entries: the triple whose transform matches most clones of every entry
best = None
import itertools
for tri in itertools.combinations(range(len(seeds)), 3):
    Tt = fit([P[i] for i in tri], [Q[i] for i in tri])
    n = 0
    for e, i, x, y, g in clones:
        if e in spawns:
            w = Tt((x, y))
            n += min(math.hypot(w[0] - sx, w[1] - sy) for _, sx, sy in spawns[e]) < 15
    if best is None or n > best[0]:
        best = (n, Tt, [seeds[i] for i in tri])
print(f"seed: entries {best[2]} ({best[0]} clones within 15 yd)")
T = best[1]
for _ in range(5):
    P, Q, errs = [], [], []
    for e, i, x, y, g in clones:
        if e not in spawns:
            continue
        w = T((x, y))
        d, s = min((math.hypot(w[0] - sx, w[1] - sy), (sx, sy)) for _, sx, sy in spawns[e])
        if d < 20:
            P.append((x, y)); Q.append(s); errs.append(d)
    T = fit(P, Q)
print(f"fit: {len(P)} clones matched within 20 yd, median error {np.median(errs):.1f} yd, p90 {np.percentile(errs, 90):.1f} yd")
for e, i, x, y, g in clones:
    if e != 245855:
        continue
    w = T((x, y))
    near = sorted((math.hypot(w[0] - sx, w[1] - sy), gu) for gu, sx, sy in spawns[245855])
    print(f"Spirit clone {i} g{g}: world ({w[0]:.1f}, {w[1]:.1f}); nearest {near[0][1]} {near[0][0]:.1f} yd, then {near[1][1]} {near[1][0]:.1f} yd")
    mates = [(e2, round(math.hypot(*(T((x2, y2)) - w)))) for e2, i2, x2, y2, g2 in clones if g2 == g and e2 != 245855]
    print(f"    pack g{g}: {mates}")
