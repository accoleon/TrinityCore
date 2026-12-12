"""amani.py SQLITE SERVERLOG ENCOUNTER_ID INSTANCE_TAG [WINDOW_LOG WINDOW_TAG]
Per Restless Amani of one Nek'zali pull: rise, ring, landing, the step onto the arena floor (Server.log t), and the bots'
first damage on it (bot event log Combat.damage.done); per Amani wave, the bots' damage on Nek'zali / all their damage
from the wave's first rise to 20 s after it."""
import sys, re, json, sqlite3, collections
db, logf, enc, tag = sys.argv[1], sys.argv[2], int(sys.argv[3]), sys.argv[4]
wlog, wtag = (sys.argv[5], sys.argv[6]) if len(sys.argv) > 6 else (logf, tag)
c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
start, end, result = c.execute("SELECT opened_ms, ended_ms, result FROM encounter WHERE id=?", (enc,)).fetchone()
def lines(path, tg):
    for l in open(path, errors="replace"):
        m = re.search(r"\[3470 t=([0-9.]+)s " + re.escape(tg) + r"\] (.*)", l)
        if m: yield float(m.group(1)), m.group(2)
A = collections.OrderedDict()
for t, s in lines(logf, tag):
    m = re.match(r"Restless Amani (\S+) (rises on the outer ledge|rises at|lands from the outer ledge|steps onto the arena floor|reached the Soulcoil Well|Gravebound Advance breaks|stopped short)", s)
    if m:
        a = A.setdefault(m.group(1), {"ring": "inner"})
        k = m.group(2)
        if k == "rises on the outer ledge": a["ring"] = "outer"; a.setdefault("rise", t)
        elif k == "rises at": a.setdefault("rise", t)
        elif k == "lands from the outer ledge": a["land"] = t; a["land_line"] = s
        elif k == "steps onto the arena floor": a["floor"] = t
        elif k == "reached the Soulcoil Well": a["well"] = t
        elif k == "Gravebound Advance breaks": a["broke"] = t
        else: a["short"] = t
    m = re.match(r"Restless Amani \(261509\) casts 1294729 Corpse Blight .* dies \(([^)]*)\), ([0-9.]+) yd", s)
dmg = collections.defaultdict(list)
for t, p in c.execute("SELECT e.t, e.payload FROM event e WHERE e.subsystem='Combat' AND e.feature='damage' AND e.type='done' AND e.t BETWEEN ? AND ? AND e.payload LIKE '%target_guid%'", (start, end + 5000)):
    j = json.loads(p); dmg[j.get("target_guid")].append(((t - start) / 1000.0, j.get("amount", 0), j.get("target_entry")))
print(f"encounter {enc}: opened {start} result {result} duration {(end-start)/1000:.1f} s")
print(f"{'amani':<44} ring  rise   land   floor  first_dmg  dmg_before_floor  well")
early = 0; n = 0
for g, a in A.items():
    full = g if g.startswith("Creature") else g
    d = sorted(dmg.get(full, []))
    first = d[0][0] if d else None
    fl = a.get("floor")
    before = sum(x[1] for x in d if fl is None or x[0] < fl - 0.5)
    n += 1
    if first is not None and (fl is None or first < fl - 0.5): early += 1
    f = lambda v: f"{v:6.1f}" if v is not None else "     -"
    print(f"{g:<44} {a['ring']:<5} {f(a.get('rise'))} {f(a.get('land'))} {f(fl)} {f(first)}     {before:>14}  {f(a.get('well'))}")
print(f"Amani: {n}; bots' first damage before the step onto the floor (0.5 s slack): {early}")
# wave windows
rises = sorted(t for t, s in lines(wlog, wtag) if re.match(r"Nek'zali the Soulcoiler \(259927\) casts 1290322", s))
waves = []
for t in rises:
    if not waves or t - waves[-1] > 10: waves.append(t)
tot_b = tot_all = 0
for w in waves:
    b = sum(x[1] for g, l in dmg.items() for x in l if w <= x[0] < w + 20 and x[2] == 259927)
    al = sum(x[1] for g, l in dmg.items() for x in l if w <= x[0] < w + 20)
    tot_b += b; tot_all += al
    print(f"wave from t={w:.1f}s: bots' damage on Nek'zali {b} of {al} ({(b/al*100 if al else 0):.1f}%)")
print(f"all waves: Nek'zali {tot_b} of {tot_all} ({(tot_b/tot_all*100 if tot_all else 0):.1f}%)")
