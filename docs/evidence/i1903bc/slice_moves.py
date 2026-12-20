#!/usr/bin/env python3
"""The Hoardmonger's moves in a slice's Server.log, read the way ref_positions.py reads the reference.

Usage: slice_moves.py SERVER_LOG
Reads the boss script's lines (`at (x, y) health H% victim V D yd` every 2 s, `leaps to ...`, `event ...`), per boss
instance: the 2 s positions, a move = a reading more than 4 yd from the held spot (the reference reader's rule), moves per
minute, hold before a move, move distance; the leaps and casts with their time from the first reading.
"""
import re
import statistics
import sys
from collections import defaultdict

AT = re.compile(r"\[(\d+)\] The Hoardmonger (\S+) instance (\d+): at \(([-\d.]+), ([-\d.]+)\) health ([\d.]+)% victim (\S+) ([\d.]+) yd")
LEAP = re.compile(r"\[(\d+)\] The Hoardmonger (\S+) instance (\d+): leaps to (.+?) ([\d.]+) yd from")
EVENT = re.compile(r"\[(\d+)\] The Hoardmonger (\S+) instance (\d+): event (\S+) spell (\d+) result (\d+)")

pos, marks = defaultdict(list), defaultdict(list)
for line in open(sys.argv[1], errors="replace"):
    m = AT.search(line)
    if m:
        pos[m[3]].append((int(m[1]), float(m[4]), float(m[5]), float(m[6]), m[7], float(m[8])))
        continue
    m = LEAP.search(line)
    if m:
        marks[m[3]].append((int(m[1]), "leap %s %s yd" % (m[4], m[5])))
        continue
    m = EVENT.search(line)
    if m:
        marks[m[3]].append((int(m[1]), "event %s %s result %s" % (m[4], m[5], m[6])))

for inst in sorted(pos, key=int):
    rows = pos[inst]
    t0 = rows[0][0] - 2000
    print("== instance %s: %d readings, %.0f s engaged" % (inst, len(rows), (rows[-1][0] - t0) / 1000.0))
    held, since, moves = None, None, []
    for t, x, y, hp, victim, vd in rows:
        s = (t - t0) / 1000.0
        d = 0.0 if held is None else ((x - held[0]) ** 2 + (y - held[1]) ** 2) ** 0.5
        mark = ""
        if held is None:
            held, since = (x, y), s
        elif d > 4.0:
            moves.append((since, s, d))
            mark = "  MOVE %.1f yd after %.0f s held" % (d, s - since)
            held, since = (x, y), s
        print("  %5.1f  (%7.1f, %7.1f) hp %5.1f  victim %-14s %5.1f yd  d %5.1f%s" % (s, x, y, hp, victim, vd, d, mark))
    span = (rows[-1][0] - t0) / 1000.0
    print("  moves %d in %.0f s -> %.2f per min" % (len(moves), span, len(moves) / (span / 60.0) if span else 0))
    if moves:
        holds = [b - a for a, b, _ in moves]
        print("  hold before move: median %.0f s, min %.0f, max %.0f; distance median %.1f yd, min %.1f, max %.1f" % (
            statistics.median(holds), min(holds), max(holds), statistics.median(m[2] for m in moves),
            min(m[2] for m in moves), max(m[2] for m in moves)))
    for t, what in marks.get(inst, []):
        print("  %5.1f  %s" % ((t - t0) / 1000.0, what))
