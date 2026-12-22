"""regained.py: who gives the health and the shields in the heavy windows (7+ creatures), k at +24 a window and member: the +24 log 26582959 (the same five specs; its healing is complete) against ours +24. own = the member itself."""
import json
from survive import *
def spells():
    import subprocess
    return {}
def table(rs):
    H, S, n = collections.Counter(), collections.Counter(), 0; ab = {}
    for r in rs:
        if r.kind == "ref": ab.update(r.d["names"]); heals = [(t, s, g, a, amt, ty) for t, s, g, a, amt, ov, ab_, ty in r.d["heals"]]
        else:
            pg = {f"Player-1-{g:08X}": g for g in r.role}; heals = [(e[0], e[1], pg[e[5]["target_guid"]], e[5]["spell"], e[5]["effective"] or 0, "heal") for e in r.d["ev"] if e[2] == "heal/done" and e[5].get("target_guid") in pg]
            for e in r.d["ev"]:
                if e[2] == "damage/taken" and e[5].get("absorbs"):
                    for x in e[5]["absorbs"].split(","):
                        if ":" in x: heals.append((e[0], None, e[1], int(x.split(":")[0]), int(x.split(":")[1]), "absorbed"))
        heals.sort(key=lambda h: h[0]); T = [h[0] for h in heals]
        for g, t, w, a, *_ in windows(r):
            if len(alive(r, t)) < 7: continue
            n += 1
            for h in heals[bisect.bisect_left(T, t):bisect.bisect_right(T, t + 3)]:
                if h[2] != g: continue
                who = "own" if h[1] == g else "healer" if h[1] is not None and r.role.get(h[1], "").split("-")[-1] in ("Resto", "Restoration") else "other"
                (S if h[5] == "absorbed" else H)[h[3], who if h[5] != "absorbed" else ""] += h[4] / 1e3
    return n, H, S, ab
A, B = table([ref("26582959")]), table([ours(n) for n in P24]); ab = A[3]
for nm, i in (("health", 1), ("shield", 2)):
    for lab, X in (("log +24", A), ("ours +24", B)):
        w = collections.Counter()
        for (sp, who), v in X[i].items(): w[who] += v / X[0]
        print(f"{nm} {lab} windows {X[0]}: {sum(w.values()):.0f}k a window", {k: round(v) for k, v in w.items()}, "|", ", ".join(f"{ab.get(sp, sp)}{' ' + who if who else ''} {v / X[0]:.0f}" for (sp, who), v in X[i].most_common(14)))
