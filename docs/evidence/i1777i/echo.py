#!/usr/bin/env python3
"""Raid finder Nek'zali 3470: the Echoes of Jawae's summon, Soul Transfer starts, first damage taken and deaths per pull
against the stored reference kills. Echo 1 and Echo 2 are the summon order (guid counter) in ours, Warcraft Logs' unit
instance 1 and 2 in the references (instance 2 is the one whose Soul Transfer comes second in every reference).

Usage: echo.py <bots-events.sqlite> <Server.log> <refs dir> <encounter ids, comma-separated>"""
import glob, json, re, sqlite3, statistics, sys

db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
log, refdir, ids = sys.argv[2], sys.argv[3], [int(x) for x in sys.argv[4].split(",")]

summon, transfer, wake = {}, {}, {}
pat = re.compile(r"\[3470 t=([\d.]+)s i(\d+)\] (?:Nek'zali the Soulcoiler \(259927\) casts 1289902|Echo of Jawae \(263050\) casts 1292248"
                 r"|Nek'zali the Soulcoiler \(259927\) the second Echo of Jawae \S+ wakes)")
with open(log, errors="replace") as f:
    for line in f:
        m = pat.search(line)
        if not m:
            continue
        t, i = float(m.group(1)), int(m.group(2))
        if "1289902" in line:
            summon.setdefault(i, t)
        elif "wakes" in line:
            wake.setdefault(i, t)
        else:
            transfer.setdefault(i, []).append(t)


def spread(xs):
    xs = [x for x in xs if x is not None]
    if not xs:
        return "-"
    return f"{statistics.median(xs):.1f} ({min(xs):.1f}-{max(xs):.1f}) n {len(xs)}"


def ours(e):
    opened, ended, instance = db.execute("select opened_ms, ended_ms, instance_id from encounter where id=?", (e,)).fetchone()
    first, died = {}, {}
    guids = [r[0] for r in db.execute("select guid from encounter_player where encounter=?", (e,))]
    for t, payload in db.execute("select t, payload from event where subsystem='Combat' and feature='damage' and type='done' "
                                 "and t between ? and ? and guid in (%s) order by t" % ",".join("?" * len(guids)), (opened, ended, *guids)):
        j = json.loads(payload)
        if j.get("target_entry") != 263050 or not j.get("target_guid"):
            continue
        g = j["target_guid"]
        first.setdefault(g, (t - opened) / 1000)
        if j.get("killed"):
            died[g] = (t - opened) / 1000
    order = sorted(first, key=lambda g: int(str(g).rsplit("-", 1)[-1], 16) if "-" in str(g) else int(g))
    echoes = [dict(first=first[g], death=died.get(g)) for g in order]
    st = transfer.get(instance, [])
    return dict(name=f"encounter {e} (i{instance})", summon=summon.get(instance), st=st, wake=wake.get(instance), echoes=echoes,
                kill=(ended - opened) / 1000)


def ref(path):
    r = json.load(open(path))
    e = next(a for a in r["adds"] if a["entry"] == 263050)
    units = sorted(e["units"], key=lambda u: u["instance"])
    return dict(name=f"{r['report']}#{r['fight']}", summon=r["casts"]["1289902"]["t_s"][0], st=r["casts"]["1292248"]["start_t_s"],
                wake=None, echoes=[dict(first=u["first_s"], death=u["death_s"]) for u in units], kill=r["duration_s"])


def row(p):
    e1, e2 = (p["echoes"] + [None, None])[:2]
    st2 = p["st"][1] if len(p["st"]) > 1 else None
    d1 = e1["death"] if e1 else None
    f = lambda x: "-" if x is None else f"{x:.1f}"
    return dict(
        summon=p["summon"], st1=p["st"][0] if p["st"] else None, st2=st2, e1_first=e1 and e1["first"], e1_death=d1,
        e2_first=e2 and e2["first"], e2_death=e2 and e2["death"],
        st2_after_d1=None if st2 is None or d1 is None else st2 - d1,
        st2_after_summon=None if st2 is None or p["summon"] is None else st2 - p["summon"],
        e2_first_after_d1=None if not e2 or d1 is None else e2["first"] - d1,
        e1_life=None if not e1 or d1 is None or p["summon"] is None else d1 - e1["first"],
        e2_life=None if not e2 or e2["death"] is None else e2["death"] - e2["first"],
        e2_life_from_st=None if not e2 or e2["death"] is None or st2 is None else e2["death"] - st2,
        kill=p["kill"], text=f"  {p['name']:24s} summon {f(p['summon'])}, Echo 1 Soul Transfer {f(p['st'][0] if p['st'] else None)}, "
        f"first damage {f(e1 and e1['first'])}, death {f(d1)} | Echo 2 Soul Transfer {f(st2)}"
        + (f" (wakes {f(p['wake'])})" if p.get("wake") is not None else "")
        + f", first damage {f(e2 and e2['first'])}, death {f(e2 and e2['death'])} | kill {p['kill']:.1f}")


pulls = [row(ours(e)) for e in ids]
refs = [row(ref(p)) for p in sorted(glob.glob(f"{refdir}/*.json"))]
for label, rows in (("Reference kills", refs), ("Our pulls", pulls)):
    print(f"{label} (s from the pull):")
    for r in rows:
        print(r["text"])
    print()
print("median (min-max) n: ours | reference")
for key, label in (("st2_after_summon", "Echo 2 Soul Transfer start after the summon"),
                   ("st2_after_d1", "Echo 2 Soul Transfer start after Echo 1's death"),
                   ("e2_first_after_d1", "Echo 2 first damage taken after Echo 1's death"),
                   ("e1_life", "Echo 1 lifetime (first damage to death)"),
                   ("e2_life", "Echo 2 lifetime (first damage to death)"),
                   ("e2_life_from_st", "Echo 2 Soul Transfer start to death"),
                   ("kill", "kill time")):
    o, r = [p[key] for p in pulls], [p[key] for p in refs]
    lo, hi = min(x for x in r if x is not None), max(x for x in r if x is not None)
    inside = sum(1 for x in o if x is not None and lo <= x <= hi)
    print(f"  {label:50s} {spread(o):28s} | {spread(r):28s} ours inside the reference range {inside}/{len(o)}")
