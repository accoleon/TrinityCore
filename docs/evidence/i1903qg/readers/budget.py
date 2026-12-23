"""budget.py S.pkl: per key, where the trash damage goes (first health of the killed, health the killed got back, creatures not killed) and how much of it falls inside boss fights; creatures killed; seconds."""
import sys, statistics as st, collections as C; import lib
S = lib.load(sys.argv[1]); F = {20: .668, 21: .749, 24: 1.}
base = C.defaultdict(list)
for x in S.values():
    q = C.Counter()
    for d in x.s["d"]: q[d[5]] += d[3]
    for g in x.kill: base[x.ent[g]].append(q[g] / F[x.s["lv"]])
base = {e: sorted(v)[len(v) // 4] for e, v in base.items()}
print("key | end | trash combat s | boss s | out of combat s | trash damage G on +24 scale: all, first health of killed, given back, not killed | in boss fights | killed | damage to 1-hp-scaled k/s"); R = {}
for k, x in S.items():
    f = F[x.s["lv"]]; q = C.Counter(); inb = 0
    for d in x.s["d"]:
        if d[6] in lib.BOSS: continue
        q[d[5]] += d[3] / f
        if x.inboss[int(d[0])]: inb += d[3] / f
    kd = [g for g in q if g in x.kill]; first = sum(min(base[x.ent[g]], q[g]) for g in kd); back = sum(q[g] for g in kd) - first; nk = sum(q[g] for g in q if g not in x.kill)
    b = sum(x.inboss); t = len(x.trash); back_by = C.Counter()
    for g in kd: back_by[x.ent[g]] += (q[g] - min(base[x.ent[g]], q[g])) / 1e6
    print(k, x.s["lv"], "|", round(x.s["end"]), "|", t, "|", b, "|", x.n - t - b, "|", *(f"{v / 1e9:.2f}" for v in (sum(q.values()), first, back, nk)), "|", f"{inb / 1e9:.2f}", "|", len(kd), "|", {e: round(v) for e, v in back_by.most_common(5)})
