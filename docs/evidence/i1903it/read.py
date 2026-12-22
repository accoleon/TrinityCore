"""read.py DB: one line per party of the wave (suffix of the tank's name) from its key's start, the merged branches' rows and the timers."""
import sqlite3, sys, json, csv, collections as C
from pathlib import Path

c = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
pulls = Path(__file__).parent.parent / "i1903ip" / "readers" / "route-pulls.tsv"
PULL5 = {int(r["spawn_id"]) for r in csv.DictReader(open(pulls), delimiter="\t") if r["difficulty_id"] == "8" and r["pull"] == "5"}
names = dict(c.execute("select guid,name from bot"))
party = {g: n[-2:] for g, n in names.items() if n[-2:] in ("ta", "tb", "tc", "td", "te", "tf", "tg", "th")}
rows = [(t, g, f"{f}.{ty}", json.loads(p)) for t, g, f, ty, p in c.execute("select t,guid,feature,type,payload from event order by t,id")]
start, group = {}, {}
for t, g, k, d in rows:
    if g in party:
        s = party[g]
        if k == "run.keystone" and d.get("result") == "running":
            start.setdefault(s, t)
        if d.get("group"):
            group[d["group"]] = s
last = max(r[0] for r in rows)
for s in sorted(start):
    R = [(t, g, k, d) for t, g, k, d in rows if (party.get(g) == s or group.get(d.get("group")) == s) and t >= start[s]]
    rel = lambda t: round((t - start[s]) / 1000)
    dead, t5 = set(), None
    for t, g, k, d in R:
        if k == "pull.kill" and d.get("spawn_id") in PULL5:
            dead.add(d["spawn_id"])
            if dead == PULL5 and t5 is None:
                t5 = rel(t)
    boss = next((rel(t) for t, g, k, d in R if k == "pull.engaged" and d.get("entry") == 241812), None)
    print(f"== {s}: window {rel(last)} s, pull 5 dead {t5}, Hoardmonger engaged {boss}, deaths {[rel(t) for t, g, k, d in R if k == 'death.died'][:12]}")
    chain = C.Counter(d["result"] for t, g, k, d in R if k == "pull.chain")
    print("  pull.chain", dict(sorted(chain.items())))
    print("  begin", [(rel(t), d.get("living")) for t, g, k, d in R if k == "pull.chain" and d["result"] == "begin"], "stands",
          [(rel(t), d.get("fighting")) for t, g, k, d in R if k == "pull.chain" and d["result"] == "stand"])
    use = [(rel(t), d.get("use_entry"), d.get("spawn"), d.get("result")) for t, g, k, d in R if k == "gate.use"]
    print(f"  gate.use {len(use)} (with spawn {sum(1 for u in use if u[2])}) {use[:4]}")
    print("  pull.carry", [(rel(t), d["result"]) for t, g, k, d in R if k == "pull.carry"][:24])
for key in ("hit_in_ms", "group_ready", "enraged_s"):
    hits = [(k, party.get(g), d) for t, g, k, d in rows if key in d]
    print(f"{key}: {len(hits)} rows", dict(C.Counter(k for k, _, _ in hits)))
    for h in hits[:3]:
        print("   ", h[0], h[1], json.dumps(h[2])[:600])
for timer in ("pull_way", "gather_choose", "cooldown_plan", "member_wait"):
    P = [d for t, g, k, d in rows if k == "perf.window" and d.get("timer") == timer]
    print(f"timer {timer}: calls {sum(d['calls'] for d in P)}, longest {max((d['max_us'] for d in P), default=None)} us, total {sum(d['total_us'] for d in P)} us")
