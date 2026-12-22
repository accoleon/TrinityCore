"""feast.py: one Feast of Misery 1238725 on one member other than the tank: ticks, first tick after the Spirit's first contact, raw size of a tick, what the whole cast took (raw; after reductions, before shields; health lost),
the most in any 5 s (what `bot_gather_incoming`.`other_spike` stands for), as a share of maximum health; health at the first tick and the lowest during it, all damage and healing included; members dead in it."""
from common import *
def casts(r):
    by = collections.defaultdict(list)
    for h in r.hits:
        if h[2] == FEAST and h[1] != r.tank and h[9]: by[h[1], h[3]].append(h)
    for (g, m), v in by.items():
        c = [[v[0]]]
        for h in v[1:]:
            c[-1].append(h) if h[0] - c[-1][-1][0] < 3 else c.append([h])
        for x in c: yield g, m, x
if __name__ == "__main__":
    for lab, rs in [(f"logs +{ref(s).key}", [ref(s)]) for s in REFS] + [("ours +24", [ours(n) for n in P24]), ("ours +20", [ours(n) for n in P20])]:
        C = [(r, *c) for r in rs for c in casts(r)]; full = [c for c in C if len(c[3]) >= 3]
        net = [sum(h[5] if r.kind == "ours" else h[6] + h[7] for h in x) / 1e3 for r, g, m, x in full]; five = [max(sum((h[5] if r.kind == "ours" else h[6] + h[7]) for h in x if a[0] <= h[0] < a[0] + 5) for a in x) / 1e3 for r, g, m, x in full]
        low = [min(min(h[8] / h[9] for h in r.hits if h[1] == g and h[9] and x[0][0] <= h[0] <= x[-1][0] + .1), 1) for r, g, m, x in full]; st0 = [min(1, (x[0][8] + x[0][6]) / x[0][9]) for r, g, m, x in full]
        first = [x[0][0] - r.mobs[m][0] for r, g, m, x in C if m in r.mobs and x[0][0] - r.mobs[m][0] < 20]
        print(f"{lab:9s} casts on a member {len(C):3d} ticks {dict(sorted(collections.Counter(len(c[3]) for c in C).items()))} | first tick s {q(first)} | raw tick k {q([h[5] / 1e3 for r, g, m, x in full for h in x]) if rs[0].kind == 'ref' else '-':14s} | whole cast after reductions k {q(net)}, max {max(net):.0f} | any 5 s {q(five)} = {q([f * 1e3 / x[0][9] for f, (r, g, m, x) in zip(five, full)])} of max health | health at start {q(st0)}, lowest {q(low)}, at 0: {sum(l <= 0 for l in low)}")
