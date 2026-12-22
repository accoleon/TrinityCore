"""The projection of the server (project.cpp, built from src/server/game/Bots/BotGatherProjection.h by build.sh) for the replays."""
import ctypes, collections, re
from pathlib import Path
HERE = Path(__file__).resolve().parent
D = ctypes.c_double
LIB = {}
for v in ("old", "new", "m1.0", "m1.25", "dbg", "r1.15", "r1.3", "r1.5"):
    p = Path(f"/tmp/fi/{v}.so")
    if p.exists():
        LIB[v] = ctypes.CDLL(str(p)); LIB[v].project.argtypes = [ctypes.c_int, ctypes.POINTER(D), ctypes.c_int, ctypes.POINTER(D), D, D, D, ctypes.c_int, D, D, D] + [ctypes.POINTER(D)] * 3
HP = {241808: 31.255e6, 241809: 6.523e6, 245855: 40.77e6, 241813: 27.28e6, 241814: 24.65e6, 241816: 24.5e6}
ROWS = {}
FROM = {245855: 9.8}   # seconds a creature fights before its first spike (spikes.py: the first decile)
for line in (HERE.parents[2] / "sql/updates/characters/master/2026_12_21_01_characters_bot_gather_incoming.sql").read_text().splitlines():
    m = re.search(r"VALUES \((\d+),24,(\d+),(\d+),", line)
    if m: ROWS[int(m[1])] = [float(m[2]), float(m[3]), 0.0]
for e, s in ((245855, 1337e3), (241816, 996e3), (241814, 618e3), (241813, 517e3)): ROWS[e][2] = s
for r in ROWS.values(): r[2] = r[2] or 10 * r[1]


def project(ver, targets, bodies, draw, d1, exp, lust, gain, ready, heal):
    """targets [(health, entry, arrive[, already fighting])], bodies [(tank, pool, max, reach, self)] -> (kill s or None, first end s or None, index, lowest end pool share)"""
    t = (D * (8 * len(targets)))(*[x for h, e, a, *f in targets for x in (h, e, ROWS[e][0], ROWS[e][1], ROWS[e][2], a, 0 if any(f) else FROM.get(e, 0), any(f))])
    b = (D * (5 * len(bodies)))(*[x for z in bodies for x in z]); k, s, l = D(), D(), D()
    i = LIB[ver].project(len(targets), t, len(bodies), b, draw, d1, exp, int(bool(lust)), gain, ready, heal, k, s, l)
    return (k.value if k.value >= 0 else None), (s.value if s.value >= 0 else None), i, l.value
