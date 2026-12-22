"""selfheal.py: effective healing and shields a minute with 4+ creatures alive, k, per member's role, for the abilities with the largest gap: the +24 log 26582959 against ours +24."""
from survive import *
from regained import spells
def per(rs):
    C = collections.Counter(); mins = 0; sz = collections.defaultdict(list)
    for r in rs:
        ok = {t for t in range(int(r.hoard) + 1) if len(alive(r, t)) >= 4}; mins += len(ok) / 60; rn = lambda g: {"Restoration": "Resto", "Brewmaster": "Tank"}.get(r.role[g].split("-")[-1], r.role[g].split("-")[-1])
        if r.kind == "ref":
            for t, s, g, a, amt, ov, ab_, ty in r.d["heals"]:
                if int(t) in ok: C[r.d["names"].get(a, a), rn(g)] += amt / 1e3; sz[r.d["names"].get(a, a)].append(amt / 1e3)
        else:
            pg = {f"Player-1-{g:08X}": g for g in r.role}
            for t, g, k, x, y, p in r.d["ev"]:
                if int(t) not in ok or t < 0: continue
                if k == "heal/done" and p.get("target_guid") in pg: C[NM.get(p["spell"], p["spell"]), rn(pg[p["target_guid"]])] += (p["effective"] or 0) / 1e3; sz[NM.get(p["spell"], p["spell"])].append((p["effective"] or 0) / 1e3)
                if k == "damage/taken" and p.get("absorbs"):
                    for q_ in p["absorbs"].split(","):
                        if ":" in q_: a, v = map(int, q_.split(":")[:2]); C[NM.get(a, a), rn(g)] += v / 1e3; sz[NM.get(a, a)].append(v / 1e3)
    return {k: v / mins for k, v in C.items()}, mins, sz
NM = {}
for s in REFS: NM.update(ref(s).d["names"])
a, ma, sa = per([ref("26582959")]); b, mb, sb = per([ours(n) for n in P24]); print(f"minutes {ma:.1f} log, {mb:.1f} ours")
for ro in ("Resto", "Feral", "Arms", "Outlaw"):
    k = {x for x, r_ in list(a) + list(b) if r_ == ro}; print(ro, f"all: log {sum(v for (x, r_), v in a.items() if r_ == ro):.0f} ours {sum(v for (x, r_), v in b.items() if r_ == ro):.0f} |", ", ".join(f"{x} {a.get((x, ro), 0):.0f}/{b.get((x, ro), 0):.0f}" for x in sorted(k, key=lambda x: -abs(a.get((x, ro), 0) - b.get((x, ro), 0)))[:11]))
