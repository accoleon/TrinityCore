"""The reference's seconds out of combat (mplus-ref 26582959, Warcraft Logs Rq8vjW6TXLaMwYPA#1) on split.py's definition, and what
each member does in them.

usage: ref_split.py [FROM TO]      fight seconds, default 0 270 (The Hoardmonger's pull)

fight = a second in which, or in the one before, a member dealt or took damage from a creature. Per gap: length, the tank's
distance walked, casts per member. Then the tank's walk while the last creatures of a stand die: for each creature death that
no other death within 12 yd of the tank follows for 5 s, how far the tank already is from the corpse."""
import collections, importlib.machinery, importlib.util, math, os, sys
ROOT = os.environ.get("WOW_ROOT", "/home/accoleon/wowmidnight")
L = importlib.machinery.SourceFileLoader("mpc", f"{ROOT}/tools/mplus-compare/mplus-compare")
mpc = importlib.util.module_from_spec(importlib.util.spec_from_loader("mpc", L)); sys.modules["mpc"] = mpc; L.exec_module(mpc)
lo, hi = (float(sys.argv[1]), float(sys.argv[2])) if len(sys.argv) > 2 else (0.0, 270.0)
ref = mpc.resolve_ref("26582959", mpc.WclCache(mpc.runtime_root() / "cache" / "warcraftlogs"))
pl = ref.players(); actors, ab = ref.master()
tank = ref.by_role("tank")[0]; T = f"{tank}.0"
dmg = [d[0] for v in mpc.ref_player_damage(ref, lo, hi).values() for d in v]
taken = [ref.fs(e["timestamp"]) for e in ref.events("DamageTaken", "Friendlies", lo, hi)
         if e["type"] == "damage" and e.get("targetID") in pl and e.get("sourceID") not in pl]
n = int(hi - lo); fight = [False] * (n + 2)
for t in dmg + taken:
    for b in (int(t - lo), int(t - lo) + 1):
        if 0 <= b < len(fight): fight[b] = True
casts = mpc.ref_player_casts(ref, lo, hi, 250)
name = lambda s: ab.get(s, str(s))
def track(a, z):
    P = [p for p in ref.positions().get(T, []) if a <= p[0] <= z]
    d = sum(math.dist(x[1:3], y[1:3]) for x, y in zip(P, P[1:])); return P, d
print(f"window {lo:.0f}-{hi:.0f} s, in combat {sum(fight[:n])} s = {sum(fight[:n]) / n:.2f}")
b = 0
while b < n:
    if fight[b]: b += 1; continue
    e = b
    while e < n and not fight[e]: e += 1
    P, d = track(lo + b - 1, lo + e + 1)
    where = (f"({P[0][1]:.0f},{P[0][2]:.0f}) -> ({P[-1][1]:.0f},{P[-1][2]:.0f}) straight {math.dist(P[0][1:3], P[-1][1:3]):.0f}" if P else "no position")
    print(f"\ngap {lo + b:.0f}-{lo + e:.0f} ({e - b} s) tank walks {d:.0f} yd {where}")
    for a, p in pl.items():
        cs = [f"{t:.1f} {name(s)}" for t, s, _, _ in casts.get(a, []) if lo + b - 2 <= t <= lo + e + 1]
        print(f"   {p['spec']:20s} {'; '.join(cs)}")
    b = e
print("\nthe tank at the last deaths of a stand")
dead = []
for e in ref.events("Deaths", "Enemies", lo, hi, check=False):
    if e["type"] == "death": dead.append((ref.fs(e["timestamp"]), f'{e["targetID"]}.{e.get("targetInstance", 0)}', actors.get(e["targetID"], {}).get("name")))
dead = [d for d in dead if d[2] and actors.get(int(d[1].split('.')[0]), {}).get('type') == 'NPC']
for i, (t, k, nm) in enumerate(dead):
    if i + 1 < len(dead) and dead[i + 1][0] - t < 5: continue
    c, tp = ref.near(k, t, 2.0), ref.near(T, t, 1.0)
    v = ref.speed(T, t)
    print(f"   {t:6.1f} {nm:24s} tank-corpse {math.dist(c[1:3], tp[1:3]) if c and tp else -1:5.1f} yd, tank speed {v if v is None else round(v, 1)}; next death {dead[i + 1][0] - t if i + 1 < len(dead) else 0:.0f} s later")
