#!/usr/bin/env python3
"""Raid finder Nek'zali 3470: damage by target per phase and enemy unit lifetimes of our pulls against the spread of the
stored reference kills (schema 4 exports, `wcl-ref export --report CODE --fight N --out DIR`).

Phases are cut the way Warcraft Logs cuts the reference: phase 1 from the pull, phase 2 from the first Tether of Awakening
cast (1295196, Server.log `[3470 t=..s iN] Echo of Jawae (263050) casts 1295196`), phase 3 from the Stage Two note (the
second Echo of Jawae's death). telemetry --ref cuts ours at the Intermission note (the Ritual of Awakening cast, about 23 s
before the tether), so its phase 1 and 2 rows pair different spans; both cuts are printed.

Usage: nekzali.py <bots-events.sqlite> <Server.log> <refs dir> <encounter ids, comma-separated>"""
import glob, json, re, sqlite3, statistics, sys

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
log, refdir, ids = sys.argv[2], sys.argv[3], [int(x) for x in sys.argv[4].split(",")]
NAMES = {259927: "Nek'zali the Soulcoiler", 263050: "Echo of Jawae", 261509: "Restless Amani", 261477: "Venomfang Juggernaut"}
ENTRIES = (259927, 263050, 261509)
LO, HI = 0.75, 1.33

tether, stage_note = {}, {}
pat = re.compile(r"\[3470 t=([\d.]+)s i(\d+)\] Echo of Jawae \(263050\) casts 1295196")
with open(log, errors="replace") as f:
    for line in f:
        m = pat.search(line)
        if m:
            tether.setdefault(int(m.group(2)), float(m.group(1)))


def ours(e):
    opened, ended, instance = db.execute("select opened_ms, ended_ms, instance_id from encounter where id=?", (e,)).fetchone()
    end_s = (ended - opened) / 1000
    guids = [r[0] for r in db.execute("select guid from encounter_player where encounter=?", (e,))]
    notes = db.execute("select t_ms, text from encounter_note where encounter=? and key='stage' order by t_ms", (e,)).fetchall()
    inter = next(t / 1000 for t, s in notes if "-> Intermission" in s)
    two = next(t / 1000 for t, s in notes if "-> Stage Two" in s)
    hits = []
    q = ("select t, payload from event where subsystem='Combat' and feature='damage' and type='done' and t between ? and ? "
         "and guid in (%s) order by t" % ",".join("?" * len(guids)))
    for t, payload in db.execute(q, (opened, ended, *guids)):
        j = json.loads(payload)
        if j.get("target_entry") in NAMES and j.get("target_guid") is not None:
            hits.append(((t - opened) / 1000, j["target_entry"], j["target_guid"], j.get("amount") or 0, bool(j.get("killed"))))
    cuts = {"tether": [0.0, tether[instance], two, end_s], "notes": [0.0, inter, two, end_s]}
    phases = {}
    for name, c in cuts.items():
        ph = []
        for i in range(3):
            a, b = c[i], c[i + 1]
            got = {}
            for t, entry, _, amount, _ in hits:
                if a <= t < b or (i == 2 and t >= a):
                    got[entry] = got.get(entry, 0) + amount
            ph.append(dict(start=a, end=b, targets=got))
        phases[name] = ph
    first, died, entry_of = {}, {}, {}
    for t, entry, guid, _, killed in hits:
        first.setdefault(guid, t)
        entry_of[guid] = entry
        if killed:
            died[guid] = t
    units = {}
    for guid, a in sorted(first.items(), key=lambda kv: kv[1]):
        units.setdefault(entry_of[guid], []).append(dict(first=a, death=died.get(guid), life=(died.get(guid, end_s)) - a,
                                                         alive=guid not in died))
    deaths = db.execute("select coalesce(sum(deaths),0) from encounter_player where encounter=?", (e,)).fetchone()[0]
    return dict(id=e, instance=instance, kill=end_s, tether=tether[instance], inter=inter, two=two, phases=phases, units=units,
                deaths=deaths)


def ref(path):
    r = json.load(open(path))
    ph = []
    for p in r["damage_done"]["phases"]:
        ph.append(dict(start=p["start_s"], end=p["end_s"], targets={t["entry"]: t["amount"] for t in p["targets"]}))
    units = {a["entry"]: [dict(first=u["first_s"], death=u["death_s"], life=u["lifetime_s"], alive=u["alive"]) for u in a["units"]]
             for a in r.get("adds") or []}
    return dict(name=f"{r['report']}#{r['fight']}", kill=r["duration_s"], rank=r.get("rank"), phases=ph, units=units)


def spread(xs):
    xs = [x for x in xs if x is not None]
    if not xs:
        return "-"
    return f"{statistics.median(xs):.1f} ({min(xs):.1f}-{max(xs):.1f})"


def ratio(a, b):
    return a / b if b else None


def flag(r):
    if r is None:
        return "n/a"
    return "pass" if LO <= r <= HI else ("low" if r < LO else "high")


pulls = [ours(e) for e in ids]
refs = [ref(p) for p in sorted(glob.glob(f"{refdir}/*.json"))]

print("Reference kills (schema 4 exports):")
for r in refs:
    amani = r["units"].get(261509, [])
    echo = r["units"].get(263050, [])
    print(f"  {r['name']:22s} kill {r['kill']:.1f} s, phase 2 at {r['phases'][1]['start']:.1f} s, phase 3 at "
          f"{r['phases'][2]['start']:.1f} s; Restless Amani units {len(amani)} (alive at kill {sum(u['alive'] for u in amani)}), "
          f"damage {sum(p['targets'].get(261509, 0) for p in r['phases'])/1e6:.1f} M; Echo of Jawae deaths "
          f"{[round(u['death'],1) if u['death'] is not None else 'alive' for u in echo]}")
print()
print("Per reference kill, damage by target per phase: M (k/s)")
for r in refs:
    cells = []
    for i in range(3):
        d = r["phases"][i]["end"] - r["phases"][i]["start"]
        cells.append(f"p{i+1} {d:.0f}s " + ", ".join(f"{NAMES[e].split()[0]} {r['phases'][i]['targets'].get(e, 0)/1e6:.1f} ({r['phases'][i]['targets'].get(e, 0)/1e3/d:.0f})"
                                                   for e in ENTRIES if r["phases"][i]["targets"].get(e, 0) >= 0.05e6))
    print(f"  {r['name']:22s} kill {r['kill']:.1f} s | " + " | ".join(cells))
print()
print("Our pulls:")
for p in pulls:
    amani = p["units"].get(261509, [])
    echo = p["units"].get(263050, [])
    jug = sum(ph["targets"].get(261477, 0) for ph in p["phases"]["tether"])
    print(f"  encounter {p['id']:2d} (i{p['instance']}): kill {p['kill']:.1f} s, deaths {p['deaths']}, Intermission note {p['inter']:.1f} s, "
          f"tether {p['tether']:.1f} s, Stage Two {p['two']:.1f} s; Restless Amani units {len(amani)}; Echo of Jawae deaths "
          f"{[round(u['death'],1) if u['death'] is not None else 'alive' for u in echo]}; Juggernaut damage {jug/1e6:.1f} M")
print()

for cut in ("tether", "notes"):
    print(f"Damage by target per phase, ours cut at the {'tether (as Warcraft Logs)' if cut == 'tether' else 'stage notes (as telemetry --ref)'}; "
          f"median (min-max) over {len(pulls)} pulls and over {len(refs)} reference kills; ratio = our median / reference median")
    print(f"{'phase':5s} {'target':24s} {'ours M':>20s} {'ref M':>20s} {'ratio':>6s} {'M flag':>6s}  {'ours k/s':>22s} {'ref k/s':>22s} "
          f"{'ratio':>6s} {'k/s flag':>8s}  ours-in-ref-range")
    for i in range(3):
        for entry in ENTRIES:
            om = [ph["phases"][cut][i]["targets"].get(entry, 0) / 1e6 for ph in pulls]
            rm = [r["phases"][i]["targets"].get(entry, 0) / 1e6 for r in refs]
            ok = [ph["phases"][cut][i]["targets"].get(entry, 0) / 1e3 / max(ph["phases"][cut][i]["end"] - ph["phases"][cut][i]["start"], 1e-3) for ph in pulls]
            rk = [r["phases"][i]["targets"].get(entry, 0) / 1e3 / max(r["phases"][i]["end"] - r["phases"][i]["start"], 1e-3) for r in refs]
            if max(om + rm) < 0.5:
                continue
            ra, rs = ratio(statistics.median(om), statistics.median(rm)), ratio(statistics.median(ok), statistics.median(rk))
            inside = sum(1 for x in om if min(rm) <= x <= max(rm))
            print(f"{i+1:5d} {NAMES[entry]:24s} {spread(om):>20s} {spread(rm):>20s} {ra if ra is None else round(ra,2)!s:>6s} {flag(ra):>6s}  "
                  f"{spread(ok):>22s} {spread(rk):>22s} {rs if rs is None else round(rs,2)!s:>6s} {flag(rs):>8s}  {inside}/{len(om)}")
    print("phase lengths s: ours", [spread([ph["phases"][cut][i]["end"] - ph["phases"][cut][i]["start"] for ph in pulls]) for i in range(3)],
          "ref", [spread([r["phases"][i]["end"] - r["phases"][i]["start"] for r in refs]) for i in range(3)])
    print()

print("Enemy unit lifetimes (first damage taken to death, s) and deaths (s into the pull); median (min-max)")
for entry in (263050, 261509):
    for k in range(2 if entry == 263050 else 1):
        if entry == 263050:
            ol = [ph["units"].get(entry, [])[k]["life"] for ph in pulls if len(ph["units"].get(entry, [])) > k]
            rl = [r["units"].get(entry, [])[k]["life"] for r in refs if len(r["units"].get(entry, [])) > k]
            od = [ph["units"].get(entry, [])[k]["death"] for ph in pulls if len(ph["units"].get(entry, [])) > k]
            rd = [r["units"].get(entry, [])[k]["death"] for r in refs if len(r["units"].get(entry, [])) > k]
            label = f"{NAMES[entry]} {k+1}"
        else:
            ol = [u["life"] for ph in pulls for u in ph["units"].get(entry, []) if not u["alive"]]
            rl = [u["life"] for r in refs for u in r["units"].get(entry, []) if not u["alive"]]
            od = [u["death"] for ph in pulls for u in ph["units"].get(entry, []) if not u["alive"]]
            rd = [u["death"] for r in refs for u in r["units"].get(entry, []) if not u["alive"]]
            label = f"{NAMES[entry]} (all units)"
        rr = ratio(statistics.median(ol), statistics.median(rl)) if ol and rl else None
        past = sum(1 for x in ol if rl and x > max(rl))
        past_med = sum(1 for x in ol if rl and x > statistics.median(rl))
        print(f"  {label:28s} lifetime ours {spread(ol)} n {len(ol)}, ref {spread(rl)} n {len(rl)}, ratio {rr if rr is None else round(rr,2)} "
              f"{flag(rr)}; ours past the ref median lifetime {past_med}, past the ref longest {past}; death ours {spread(od)}, ref {spread(rd)}")
gap_o = [ph["units"][263050][1]["death"] - ph["units"][263050][0]["death"] for ph in pulls if len(ph["units"].get(263050, [])) > 1]
gap_r = [r["units"][263050][1]["death"] - r["units"][263050][0]["death"] for r in refs if len(r["units"].get(263050, [])) > 1]
print(f"  Echo of Jawae 2 death after Echo of Jawae 1 death: ours {spread(gap_o)}, ref {spread(gap_r)}, ratio "
      f"{statistics.median(gap_o) / statistics.median(gap_r):.2f}; ours past the ref longest {sum(1 for x in gap_o if x > max(gap_r))}")
gap2 = [ph["units"][263050][1]["first"] - ph["units"][263050][0]["death"] for ph in pulls if len(ph["units"].get(263050, [])) > 1]
gapr2 = [r["units"][263050][1]["first"] - r["units"][263050][0]["death"] for r in refs if len(r["units"].get(263050, [])) > 1]
print(f"  Echo of Jawae 2 first damage relative to Echo of Jawae 1 death: ours {spread(gap2)}, ref {spread(gapr2)}")
for ph in pulls:
    for e in (263050, 261509):
        for u in ph["units"].get(e, []):
            if u["alive"]:
                print(f"  alive at our kill: encounter {ph['id']} {NAMES[e]} first damage {u['first']:.1f} s, alive {u['life']:.1f} s at the kill")
amani_life_ref = [u["life"] for r in refs for u in r["units"].get(261509, [])]
print(f"  Restless Amani lifetimes in the references incl. alive at the kill: {spread(amani_life_ref)} n {len(amani_life_ref)}; "
      f"alive at the reference kill {sum(u['alive'] for r in refs for u in r['units'].get(261509, []))}")
print()
k = [p["kill"] for p in pulls]
print(f"Kill time ours {spread(k)} s n {len(k)}, deaths {sum(p['deaths'] for p in pulls)}; reference {spread([r['kill'] for r in refs])} s n {len(refs)}")
