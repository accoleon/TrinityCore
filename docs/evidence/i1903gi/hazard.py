"""hazard.py [PICKLE LEVEL]: does the projection's answer from the present state hold? For each fifth second of a fight outside a gather's walk with everybody alive: the projection of the creatures
fighting alone, and whether a member died within 30 s with no further creature joining (seconds in which another creature joins within 30 s are left out)."""
import collections, sys, beside as B, state as S
def run(parties, lvl):
    A = collections.defaultdict(lambda: [0, 0, 0]); M = collections.defaultdict(lambda: [0, 0])
    for n, q in parties.items():
        if q.p["level"] != lvl: continue
        ds = [s for s, *_ in q.p["deaths"]]
        for t in range(2, int(q.end), 5):
            F = q.fighting(t, False)
            if not F or any(a <= t < b for a, b, g in q.dead) or any(a <= t < b for a, b in q.walks): continue
            if any(t < c["a"] <= t + 30 and c["entry"] not in S.SUMMONS for c in q.cr.values()): continue
            r = B.project(q, t, F, []); fits = r[0] is not None and r[1] is None; d = any(t < s <= t + 30 for s in ds)
            k = "1-2" if len(F) < 3 else "3-5" if len(F) < 6 else "6-8" if len(F) < 9 else "9-12" if len(F) < 13 else "13+"
            a = A[k, fits]; a[0] += 1; a[1] += d
            m = q.mana(t); m = "mana 95+" if m >= .95 else "75-95" if m >= .75 else "50-75" if m >= .5 else "under 50"; b = M[m, "1-5" if len(F) < 6 else "6+"]; b[0] += 1; b[1] += d
    print(f"\n+{lvl}: creatures | projection lives: a member died within 30 s / asked | projection ends a member")
    for k in ("1-2", "3-5", "6-8", "9-12", "13+"): print(k, "|", *[f"{A[k, f][1]}/{A[k, f][0]}" + (" |" if f else "") for f in (True, False)])
    for k, v in sorted(M.items()): print(k, f"{v[1]}/{v[0]}")
if __name__ == "__main__":
    if len(sys.argv) > 2: run(S.parties(sys.argv[1]), int(sys.argv[2]))
    else: run(B.PARTIES, 20); run(B.PARTIES, 24)
