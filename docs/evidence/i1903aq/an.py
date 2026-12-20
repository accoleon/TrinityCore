"""i1903aq readings from the slice's telemetry (argv[1], bots-events.sqlite) and Server.log (argv[2]), run_id argv[3].

Prints: the keystone/boon timeline per party, the Spirit of Hunger pack (spawn 11000504) fight per party (window, Starvation
Effigy lifetimes, Insatiable Hunger applications and dispels, deaths), the Hoardmonger windows (pull time from the timer,
kill time, deaths), rotation cast_verified per minute in each window (top 8 and the tracked spells), Blade Flurry copy / source
before armor by label group, Counterstrike share of landed Tiger Palms, deaths per party."""
import json, re, sqlite3, statistics as st, sys
from collections import Counter, defaultdict

db, log, run = sys.argv[1], sys.argv[2], int(sys.argv[3])
c = sqlite3.connect(db)
names = dict(c.execute("select guid, name from bot"))
TRACK = {1064: "Chain Heal", 1241059: "Celestial Infusion", 13877: "Blade Flurry", 185763: "Pistol Shot", 12294: "Mortal Strike",
         77130: "Purify Spirit"}


def rows(feature, typ=None, where=""):
    q = "select t, guid, type, payload from event where run_id=? and feature=?" + (" and type=?" if typ else "") + where + " order by t"
    args = (run, feature) + ((typ,) if typ else ())
    for t, g, ty, p in c.execute(q, args):
        yield t, names.get(g, str(g)), ty, json.loads(p) if p else {}


def party(name):
    return name[-1]


# keystone timeline
ks = defaultdict(dict)
for t, n, _, p in rows("run", "keystone"):
    r = p.get("result")
    key = r if r != "prep" else "prep_" + p.get("stage", "")
    ks[party(n)].setdefault(key, t)
boon = defaultdict(dict)
for t, n, ty, p in rows("boon"):
    boon[party(n)].setdefault(ty + ("_" + p.get("result", "") if ty == "use" else ""), t)
for t, n, ty, p in rows("controller", "order"):
    if p.get("kind") == "boon":
        boon[party(n)].setdefault("order_" + p.get("state", ""), t)
print("== keystone and boon timeline (s from the holder row; boon from the timer start)")
for pa in sorted(ks):
    h = ks[pa].get("holder"); run0 = ks[pa].get("running")
    print(f"party {pa}: " + ", ".join(f"{k} {(v - h) / 1000:.1f}" for k, v in sorted(ks[pa].items(), key=lambda kv: kv[1])))
    if run0:
        print(f"  boon: " + ", ".join(f"{k} {(v - run0) / 1000:.1f}" for k, v in sorted(boon[pa].items(), key=lambda kv: kv[1])))
starts = {pa: ks[pa].get("running") for pa in ks}

# deaths
print("== deaths (s from the timer start)")
for t, n, ty, p in rows("death"):
    if "killer_name" in p:
        print(f"  {n} +{(t - starts[party(n)]) / 1000:.1f} killed by {p['killer_name']} {p.get('killer_entry')}")

# Spirit of Hunger pack 11000504
print("== Spirit of Hunger pack (spawn 11000504) and its Starvation Effigies")
win = {}
for t, n, ty, p in rows("pull"):
    pa = party(n)
    if ty == "engaged" and p.get("spawn_id") == 11000504:
        win.setdefault(pa, [t, None])
    if ty == "kill" and p.get("spawn_id") == 11000504 and pa in win:
        win[pa][1] = t
for pa, (a, b) in sorted(win.items()):
    eng = {}
    lives = []
    for t, n, ty, p in rows("pull"):
        if party(n) != pa or p.get("entry") != 245567 or t < a or t > b + 15000: continue
        if ty == "engaged": eng[p["guid"]] = t
        if ty == "kill" and p["guid"] in eng: lives.append((t - eng[p["guid"]]) / 1000)
    app = Counter(); cast = Counter(); ended = Counter()
    for t, n, ty, p in rows("dispel"):
        if party(n) != pa or t < a or t > b + 30000 or p.get("aura") != 1238801: continue
        if ty == "applied": app[n] += 1
        if ty == "cast": cast[(p.get("dispeller"), p.get("spell"), p.get("result"))] += 1
        if ty == "ended": ended[p.get("why")] += 1
    d = [(n, (t - a) / 1000) for t, n, ty, p in rows("death") if "killer_name" in p and party(n) == pa and a <= t <= b + 15000]
    print(f"party {pa}: engaged +{(a - starts[pa]) / 1000:.1f} s, Spirit of Hunger killed after {(b - a) / 1000:.1f} s")
    print(f"  Effigies killed {len(lives)}, lifetimes s {sorted(round(x, 1) for x in lives)} median {st.median(lives) if lives else '-'}")
    print(f"  Insatiable Hunger applied {sum(app.values())} {dict(app)}; ended {dict(ended)}; dispel casts {dict(cast)}")
    print(f"  deaths {d}")

# encounter windows
encs = list(c.execute("select id, instance_id, name, opened_ms, ended_ms, result from encounter where run_id=? order by opened_ms", (run,)))
windows = []
for i, inst, name, o, e, res in encs:
    pa = "a" if inst == 1 else "b"
    print(f"== encounter {i} {name} party {pa}: pull +{(o - starts[pa]) / 1000:.1f} s after the timer, {res} {(e - o) / 1000:.1f} s")
    windows.append((f"{name} party {pa}", pa, o, e))
for pa, (a, b) in sorted(win.items()):
    windows.append((f"Spirit of Hunger pack party {pa}", pa, a, b))

# casts per minute
print("== rotation cast_verified per minute")
for label, pa, o, e in windows:
    mins = (e - o) / 60000
    per = defaultdict(Counter)
    for t, n, ty, p in rows("rotation", "cast_verified", f" and t between {o} and {e}"):
        if party(n) == pa: per[n][p.get("spell")] += 1
    print(f"-- {label}: {mins * 60:.1f} s")
    for n in sorted(per):
        top = ", ".join(f"{s} {v / mins:.1f}" for s, v in per[n].most_common(8))
        tr = ", ".join(f"{TRACK[s]} {per[n][s] / mins:.1f}" for s in TRACK if per[n][s])
        print(f"  {n}: {top}\n     tracked: {tr}")

# Server.log: Blade Flurry copy groups, Counterstrike share
bf = re.compile(r"Blade Flurry 13877: (\S+) copies (\d+) \((\d+) dealt, (\d+) before armor\) x(\d+)% grand melee (\S+) label x(\S+) -> (\d+)")
done = re.compile(r"DmgDone caster \d+ owner (\S+) spell 100780 .* mods\[([^\]]*)\]")
taken = re.compile(r"DmgTaken victim \d+ spell 100780 ")
groups = defaultdict(list); cs = Counter()
lines = open(log, errors="replace").read().splitlines()
for i, l in enumerate(lines):
    m = bf.search(l)
    if m and int(m[4]) > 0:
        groups[(m[1][-1], m[7])].append(int(m[8]) / int(m[4]))
        continue
    m = done.search(l)
    if m and i + 1 < len(lines) and taken.search(lines[i + 1]):
        cs[(m[1], "383800:" in m[2])] += 1
print("== Blade Flurry copy / source before armor by label (x1.00 none, x1.20 Adrenaline Rush, x1.25 Flawless Form, x1.50 both;"
      " reference 0.360 / - / 0.477 / 0.522)")
for k in sorted(groups):
    v = groups[k]
    print(f"  party {k[0]} label x{k[1]}: n {len(v)} median {st.median(v):.3f}")
print("== Counterstrike 383800 on landed Tiger Palms (reference 43/47 = 91 %)")
for who in sorted({k[0] for k in cs}):
    y, n = cs[(who, True)], cs[(who, False)]
    print(f"  {who}: {y}/{y + n} ({100 * y / max(1, y + n):.0f} %)")
