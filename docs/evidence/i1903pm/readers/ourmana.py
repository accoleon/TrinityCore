"""Our healers' mana over each boss: at its first strike, the lowest, at its end, and the largest fall from the start to any later time per second."""
from lib import *
for P in parties():
    h = our_healer(P)
    V = [(t, m) for t, m in P.db.q("select t,json_extract(payload,'$.power_before') from event where guid=? and run_id=3 and feature='rotation' and type='cast_verified' and t between ? and ? order by t", h, P.start, P.last) if m is not None and m >= 0]
    mx = sorted(m for _, m in V)[-3]; V = [(t, 100 * m / mx) for t, m in V]
    alive = [t for t in P.deaths[h]]
    for name, o, e, res in bosses(P):
        w = [(t, m) for t, m in V if o <= t <= e]
        up = sum(max(0, b[1] - a[1]) for a, b in zip(w, w[1:])); dn = sum(max(0, a[1] - b[1]) for a, b in zip(w, w[1:]))
        need = max(w[0][1] - m for _, m in w); L = (e - o) / 1e3
        print(f"{P.suffix} +{P.level} {name[:10]:10} {res:5} {L:4.0f} s opens {w[0][1]:4.0f} lowest {min(m for _, m in w):4.0f} at {(min(w, key=lambda x: x[1])[0]-o)/1e3:4.0f} ends {w[-1][1]:4.0f}  need {need:3.0f} = {need/L:.2f} %/s  spent {dn/L:.2f} back {up/L:.2f} {'healer died' if any(o<=t<=e for t in alive) else ''}")
    pts = [(P.start + s * 1000) for s in range(0, int((P.last - P.start) / 1e3), 60)]
    print("   each 60 s", [round(min(V, key=lambda x: abs(x[0] - p))[1]) for p in pts][:34])
