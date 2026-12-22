"""reflect.py DB RUNS: per Spoiled Supplies volley, seconds from its first landing to our warrior's Spell Reflection presses, the throws that landed on it (R reflected, H hit) and
the time of each; the presses that fall outside a volley."""
import collections, json, sys
from dps_compare import *
c, pulls = ours(sys.argv[1], [int(r) for r in sys.argv[2].split(",")]); T = collections.Counter()
for k, t, m, o, run in pulls:
    g = next(x for x, y in m.items() if y == "Arms"); q = ",".join(map(str, m)); H = [((x - o) / 1e3, y, json.loads(p).get("outcome")) for x, y, p in c.execute(f"select t,guid,payload from event where run_id=? and guid in({q}) and t between ? and ? and type='taken' and payload like '%\"spell\":1234734,%' order by t", (run, o, o + t * 1e3))]
    P = [x for x, i in events(c, run, g, o, o + t * 1e3)[1] if i in (23920, 385391)]; V = []
    for h in H:
        if not V or h[0] - V[-1][0][0] > 12: V.append([])
        V[-1].append(h)
    used = set(); out = []
    for v in V:
        a = v[0][0]; w = [x for x in P if a - 5 <= x <= a + 6]; used |= set(w); mine = [("R" if r == "reflect" else "H") + f"{x - a:.1f}" for x, y, r in v if y == g]; T["volleys"] += 1; T["with a press"] += bool(w); T["reflected"] += any(z[0] == "R" for z in mine); T["drawn"] += bool(mine); T["hit"] += sum(z[0] == "H" for z in mine)
        out.append(f"{a:.0f}[{' '.join(f'{x - a:+.1f}' for x in w)}|{' '.join(mine)}]")
    print(run, k, " ".join(out), "| other presses", " ".join(f"{x:.0f}" for x in P if x not in used))
print(dict(T))
