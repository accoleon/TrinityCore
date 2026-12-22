"""split.py [Feral|Outlaw]: one row per ability over the stands of each creature count: casts a minute, damage events a minute, damage a hit, share of the damage a second; references (scaled to our attack power) and ours."""
from lib import *
sys.path.insert(0, "/home/accoleon/wowmidnight/dev-tools/wowdb2")
from gap import AP
def names():
    p = Path("/tmp/fy/names.pkl")
    if p.exists(): return pickle.loads(p.read_bytes())
    import wowdb2; t = wowdb2.open_table("SpellName", directory="/home/accoleon/wowmidnight/data/dbc/enUS"); n = {k: r["Name"] for k, r in t.by_id.items()}; p.write_bytes(pickle.dumps(n)); return n
N = names(); N[0] = N[1] = "Melee"


def table(ss, scale=True, a0=1, lo=0, hi=40):
    """{name: [casts, hits, damage]}, seconds"""
    T = defaultdict(lambda: [0, 0, 0.0]); sec = 0
    for s in ss:
        b = min(hi, s.len)
        if b <= lo: continue
        sec += b - lo; f = a0 / s.q.ap if s.q.ref else 1; seen = {}
        for x in s.dmg:
            if lo <= x[0] < b: r = T[N.get(x[1], str(x[1]))]; r[1] += 1; r[2] += x[2] * f
        for c in s.casts:
            if lo <= c[0] < b:
                n = N.get(c[1], str(c[1]))
                if c[0] - seen.get(n, -9) > .3: T[n][0] += 1
                seen[n] = c[0]
    return T, sec


if __name__ == "__main__":
    for spec in ([a for a in sys.argv[1:] if a in FULL] or FULL):
        rs = ref_runs(spec); a0 = AP[spec] or med([r.ap for r in rs]); RS = [s for r in rs for s in stands(r)]; OS = [s for r in our_runs(spec) for s in stands(r)]
        for b in BINS:
            A, B = [s for s in RS if bin_of(s.peak) == b], [s for s in OS if bin_of(s.peak) == b]
            (Ta, sa), (Tb, sb) = table(A, a0=a0), table(B)
            da, db = sum(r[2] for r in Ta.values()) / sa / 1e3, sum(r[2] for r in Tb.values()) / max(sb, 1) / 1e3
            print(f"\n{spec}, most alive in 0-10 s {b[0]}-{b[1]}: references {len(A)} stands {sa} s {da:.0f}k/s; ours {len(B)} stands {sb} s {db:.0f}k/s\n  {'':28s} casts/min ref  ours | hits/min  ref   ours | k a hit   ref   ours | k/s       ref   ours   diff")
            for n in sorted(set(Ta) | set(Tb), key=lambda n: -max(Ta[n][2] / sa, Tb[n][2] / max(1, sb))):
                x, y = Ta[n], Tb[n]; u, v = x[2] / sa / 1e3, y[2] / max(1, sb) / 1e3
                if max(u, v) < 4 and max(x[0] / sa, y[0] / max(1, sb)) * 60 < .8: continue
                print(f"  {n[:28]:28s} {x[0] / sa * 60:13.1f} {y[0] / max(1, sb) * 60:5.1f} | {x[1] / sa * 60:13.1f} {y[1] / max(1, sb) * 60:6.1f} | {x[2] / max(1, x[1]) / 1e3:13.1f} {y[2] / max(1, y[1]) / 1e3:6.1f} | {u:13.1f} {v:6.1f} {v - u:+6.1f}")
