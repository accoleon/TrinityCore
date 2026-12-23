"""auras.py DB OUT: every aura on the five logged players and on ours, uptime in percent of the time at the bosses, by spell and
specialization. log: Warcraft Logs buff events inside the boss windows; ours: encounter_aura of the key archive (run_id 3)."""
import sys, sqlite3, collections as C, json
sys.dont_write_bytecode = True
T = "/home/accoleon/wowmidnight-runtime/stacks/active/i1903nf/tree/docs/evidence/i1903mj/readers"; sys.path.insert(0, T)
import ref
m, r = ref.fight(); pl = r.players(); A, ab = r.master(); sp = {i: p["spec"].split("-")[1] for i, p in pl.items()}
SPECS = ["Blood", "Holy", "Arms", "Elemental", "Subtlety"]
ev = r.events("Buffs"); end = max(e["timestamp"] for e in ev)
iv = C.defaultdict(list); on = {}; srcs = C.defaultdict(set)
for e in ev:
    t = e.get("targetID")
    if t not in pl: continue
    k = (e["abilityGameID"], t)
    if e["type"] == "applybuff": on.setdefault(k, e["timestamp"]); srcs[k[0]].add(sp.get(e.get("sourceID"), "other"))
    elif e["type"] == "removebuff": iv[k].append((on.pop(k, r.start_ms), e["timestamp"]))
for k, t in on.items(): iv[k].append((t, end))
L = C.defaultdict(dict)
for (s, t), v in iv.items(): L[s][sp[t]] = 100 * sum(b - a for a, b in v) / (end - r.start_ms)
db = sqlite3.connect(sys.argv[1]); names = {250: "Blood", 65: "Holy", 71: "Arms", 262: "Elemental", 261: "Subtlety"}
tot = C.Counter(); O = C.defaultdict(C.Counter)
enc = {}
for e, g, s, pm in db.execute("select p.encounter,p.guid,p.spec,p.present_ms from encounter_player p join encounter e on e.id=p.encounter where e.run_id=3"):
    enc[e, g] = names.get(s)
    if s in names: tot[names[s]] += pm
for e, g, s, u in db.execute("select encounter,guid,spell,sum(uptime_ms) from encounter_aura group by 1,2,3"):
    if enc.get((e, g)): O[s][enc[e, g]] += u
f = lambda v: "-" if v is None else f"{v:.0f}"
print("spell name | sources in the log | log % " + "/".join(SPECS) + " | ours % at bosses")
for s in sorted(set(L) | set(O), key=lambda s: (-len(L.get(s, {})), str(ab.get(s)))):
    o = {x: 100 * O[s][x] / tot[x] for x in O.get(s, {}) if tot[x]}
    if max([*L.get(s, {}).values(), *o.values(), 0]) < .5: continue
    print(s, ab.get(s) or "?", "|", ",".join(sorted(srcs[s])), "|", "/".join(f(L.get(s, {}).get(x)) for x in SPECS), "|", "/".join(f(o.get(x)) for x in SPECS))
