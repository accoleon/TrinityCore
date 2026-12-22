"""gap_causes.py DB RUNS [SPEC CAUSE N]: every gap of over 2 s without a rotation cast given one cause (the first that applies): the walk in, a mushroom soak, the slam's
cone, ground hazard, the bellow's knock, a cast bar of its own, a walk to the boss, no move. Seconds a minute lost (past 1.5 s) per cause; with SPEC CAUSE the gaps themselves."""
import collections, json, math, sys
from dps_compare import *
from gaps import OFF
c, pulls = ours(sys.argv[1], [int(r) for r in sys.argv[2].split(",")]); R, RL = reference("26582959"); sp = mpc.Spells(); want = sys.argv[3:]
CH = {"Bladestorm": 4.2, "Killing Spree": 2.6, "Frantic Frenzy": 1.0}; tab = {}
for s in ("Brewmaster", "Arms", "Outlaw", "Feral"):
    C = collections.Counter(); N = collections.Counter(); T = 0; out = []
    for k, t, m, o, run in pulls:
        g = next(x for x, y in m.items() if y == s); t = min(t, RL); T += t / 60; ca = [(x, sp.name(i)) for x, i in events(c, run, g, o, o + t * 1e3)[1] if sp.name(i) not in OFF]
        ev = [((x - o) / 1e3, ty, X, Y, json.loads(p)) for x, ty, X, Y, p in c.execute("select t,type,x,y,payload from event where run_id=? and guid=? and t between ? and ? and type not in('done','projection','deadly','planned','white','entry','release','claim','pet_white','accepted') order by t,id", (run, g, o, o + t * 1e3))]
        for (p, a), (q, b) in zip([(0, "")] + ca, ca):
            free = max(1.5, CH.get(a, 0)); 
            if q - p <= free + .5: continue
            w = [e for e in ev if p < e[0] < q]; ty = collections.Counter(e[1] for e in w); pos = [e[2:4] for e in w if e[2]]; mv = max((math.dist(pos[0], x) for x in pos), default=0)
            haz = {str(e[4].get("kind") or e[4].get("what")) for e in w if e[1] == "hazard"}; lost = [e[4] for e in w if e[1] == "controller_end" and e[4].get("why") == "lost_control"]
            dist = [e[4]["distance"] for e in w if e[1] == "posture" and e[4].get("what") == "melee"]
            cause = "walk in" if p < 20 and mv > 25 else "soak" if ty["soak"] or any(e[4].get("kind") == "soak" and e[1] == "order" for e in w) else "cone" if "front_arc" in haz else "ground" if "ground" in haz else "knock" if ty["landed"] or ty["jump"] else "walk" if mv > 4 else "stands"
            C[cause] += q - p - free; N[cause] += 1; out.append((cause, q - p, k, p, a, b, mv, w))
    print(f"{s:11}", " ".join(f"{x} {v / T:.1f} ({N[x]})" for x, v in C.most_common()), f"| sum {sum(C.values()) / T:.1f} s a minute")
    if want and want[0] == s:
        for x in sorted((x for x in out if x[0] == want[1]), key=lambda x: -x[1])[: int(want[2])]:
            print(f"  {x[2]} {x[3]:.1f} for {x[1]:.1f} {x[4]} > {x[5]} moved {x[6]:.0f}: " + " ".join(f"{e[0] - x[3]:.1f}{e[1]}:{str(e[4].get('what') or e[4].get('why') or e[4].get('reason') or e[4].get('gate') or '')[:20]}{':' + sp.name(e[4]['spell'])[:16] if str(e[4].get('spell') or '').isdigit() else ''}{'%.0f' % e[4]['distance'] if isinstance(e[4].get('distance'), float) else ''}" for e in x[7] if e[1] not in ("taken",))[:620])
