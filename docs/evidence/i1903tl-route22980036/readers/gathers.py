"""gathers.py ARCHIVE: i1903sg's reader for every gather of both routes. Per key: each pull chain of the guide with the planner's first
decision (Group.pull.capacity), the rows that end the draw, the creatures struck in the chain before its last one died, the decisions that cut a gather, the passages
with their means and result, unplanned joins, and the party's damage a fight second."""
from common import *
import collections
CHAINS = {r: collections.OrderedDict() for r in ("blood", "log-22980036")}
for line in open("/home/accoleon/wowmidnight/stacks/active/i1903tl/work/guides/den-of-nalorakk.guide"):
    if m := re.match(r"pull (\d+) of (blood|log-22980036) spawn (\S+)", line):
        CHAINS[m[2]][int(m[1])] = {int(x) for x in m[3].split(",")}
S = {r: collections.Counter() for r in CHAINS}
for k, (label, run, inst, start, end) in KEYS.items():
    r = ROUTE[k]
    if not guids(k): continue
    print(f"== {label} {r}")
    first = {}
    for t, g, p in rows(k, "pull", "engaged"):
        if p.get("spawn_id"): first.setdefault(p["spawn_id"], sec(k, t))
    dec, chain = rows(k, "pull", "capacity"), rows(k, "pull", "chain")
    for c_, spawns in CHAINS[r].items():
        d = [(sec(k, t), p) for t, g, p in dec if p.get("result") == "decide" and p.get("chain") == c_]
        gathered = [(sec(k, t), p) for t, g, p in chain if p.get("chain") == c_ and p.get("result") in ("gathered", "collapse_bound", "timeout", "stop")]
        hit = sorted(first[s] for s in spawns if s in first)
        if not d and not hit: continue
        out = [f"{s:.0f} s {p.get('pulls_taken')}/{p.get('pulls_total')} pulls, {p.get('chosen')} of {p.get('ceiling')} creatures, parts {p.get('parts')}, {p.get('reason')}/{p.get('spare_why')}, death chance {p.get('proj_death_chance', 0):.2f} kill {p.get('proj_kill_s', 0):.0f} s" for s, p in d]
        cut = bool(d) and (d[0][1].get("pulls_taken", 0) < d[0][1].get("pulls_total", 0) or d[0][1].get("parts", 0) > 1)
        S[r][f"{c_} keys"] += 1; S[r][f"{c_} cut at first"] += cut; S[r][f"{c_} never decided"] += not d
        print(f"   chain {c_} ({len(spawns)}): first blows {hit[0]:.0f}-{hit[-1]:.0f} s on {len(hit)}" if hit else f"   chain {c_} ({len(spawns)}): not struck", "| decided", " ; ".join(out) or "never", "|", "; ".join(f"{s:.0f} s {p['result']} alive {p.get('alive')} of {p.get('pack')}" for s, p in gathered[:4]))
    for t, g, p in rows(k, "passage", "means"):
        print(f"   passage {p.get('passage')} {sec(k, t):.0f} s means {p.get('means')} offers {p.get('offers')}")
    for t, g, p in rows(k, "passage", "result"):
        print(f"   passage {p.get('passage')} {sec(k, t):.0f} s result {p.get('result')} means {p.get('means')} awake {p.get('awake')} {p.get('ms', 0) / 1000:.0f} s pull {p.get('pull')}")
        S[r][f"passage {p.get('passage')} {p.get('result')}"] += 1
    for t, g, p in chain:
        if p.get("result") == "joined":
            later = rows(k, "death", "died", t, t + 30000)
            print(f"   {sec(k, t):.0f} s joined chain {p.get('chain')} creatures {p.get('joined')} fighting {p.get('fighting')} death chance {p.get('chance', 0):.2f} deaths in 30 s {len(later)}")
            S[r]["joins"] += 1; S[r]["joined creatures"] += p.get("joined", 0)
    b = blows(k)
    fight = sum(z - a for a, z in spans(b, 5000)) / 1000
    g = ",".join(map(str, guids(k)))
    dmg, = c.execute(f"select sum(amount) from damage_done where run_id=? and t between ? and ? and guid in ({g}) and flags&4=0", (run, start, end)).fetchone()
    print(f"   damage {dmg / 1e6:.0f} M in {fight:.0f} fight s = {dmg / 1e6 / fight:.2f} M a fight second")
for r, n in S.items(): print("ALL", r, dict(n))
