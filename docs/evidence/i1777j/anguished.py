#!/usr/bin/env python3
"""Raid finder Nek'zali 3470, Anguished Echoes (1294846): hit times per stage, hits per kill and damage per hit.
Ours from Server.log (`casts 1295585` launches, `Anguished Echoes lands ... N player(s) struck` landings; Stage Two from the
stage note) and bots-events.sqlite (1294846 damage taken by the encounter's players); retail from the wcl-ref events dumps
(1294846 damage rows; Stage Two = phase 3 of the schema 4 export).
Usage: anguished.py <refs json dir> <retail events dir> [<label>=<Server.log>:<bots-events.sqlite>:<ids> ...]"""
import glob, json, re, sqlite3, statistics, sys, collections


def spread(v):
    return f"{statistics.median(v):.1f} ({min(v):.1f}-{max(v):.1f})" if v else "-"


refdir, evdir = sys.argv[1], sys.argv[2]
s2 = {}
for p in glob.glob(refdir + "/*.json"):
    d = json.load(open(p))
    s2[f"{d['report']}-{d['fight']}"] = d["phases"][2]["t_s"]
R1, R2, Rn1, Rn2, Ramt = [], [], [], [], []
print("retail: kill, Stage One hit times from the pull, Stage Two hit times from its start")
for f in sorted(glob.glob(evdir + "/*.txt")):
    code = f.rsplit("/", 1)[1][:-4]
    if code not in s2:
        continue
    one, two = [], []
    for l in open(f, errors="replace"):
        if " 1294846 " in l and " damage " in l and re.match(r"\s+[\d.]+\s+damage", l):
            t = float(l.split()[0])
            m = re.search(r"\s(\d+)(?: \+(\d+)abs)?\s+1294846", l)
            if m:
                Ramt.append(int(m.group(1)) + int(m.group(2) or 0))
            (one if t < s2[code] else two).append(round(t if t < s2[code] else t - s2[code], 1))
    R1 += one; R2 += two; Rn1.append(len(one)); Rn2.append(len(two))
    print(f"  {code}: S1 {len(one)} {one} | S2 {len(two)} {two}")
print(f"  pooled: S1 times {spread(R1)}, hits/kill {spread(Rn1)}; S2 offsets {spread(R2)}, hits/kill {spread(Rn2)}; damage per hit {spread([a/1000 for a in Ramt])} k")

for arg in sys.argv[3:]:
    label, rest = arg.split("=", 1)
    log, dbp, ids = rest.split(":")
    db = sqlite3.connect(f"file:{dbp}?mode=ro", uri=True)
    inst = {r[0]: r[1] for r in db.execute(f"select id, instance_id from encounter where id in ({ids})")}
    two, L, M = {}, collections.defaultdict(list), collections.defaultdict(list)
    for l in open(log, errors="replace"):
        m = re.search(r"\[3470 t=([\d.]+)s i(\d+)\] (.*)", l)
        if not m:
            continue
        t, i, s = float(m.group(1)), int(m.group(2)), m.group(3)
        if "stage Intermission -> Stage Two" in s:
            two[i] = t
        if "casts 1295585" in s:
            M[i].append(t)
        if s.startswith("Anguished Echoes lands"):
            L[i].append((t, int(re.search(r": (\d+) player", s).group(1))))
    O1, O2, On1, On2, amt = [], [], [], [], []
    print(f"ours {label}: encounter, launches and hits per stage (Stage One from the pull, Stage Two from its start)")
    for e, i in sorted(inst.items()):
        st = two.get(i, 1e9)
        m1 = [round(t, 1) for t in M[i] if t < st]; m2 = [round(t - st, 1) for t in M[i] if t >= st]
        h1 = [round(t, 1) for t, n in L[i] for _ in range(n) if t < st]; h2 = [round(t - st, 1) for t, n in L[i] for _ in range(n) if t >= st]
        O1 += h1; O2 += h2; On1.append(len(h1)); On2.append(len(h2))
        guids = [r[0] for r in db.execute("select guid from encounter_player where encounter=?", (e,))]
        o, c = db.execute("select opened_ms, ended_ms from encounter where id=?", (e,)).fetchone()
        amt += [r[0] for r in db.execute(
            f"select json_extract(payload,'$.original') from event where subsystem='Combat' and feature='damage' and type='taken' and t between ? and ? "
            f"and json_extract(payload,'$.spell')=1294846 and json_extract(payload,'$.outcome')!='miss' and guid in ({','.join('?'*len(guids))})", (o, c, *guids)) if r[0]]
        print(f"  {e} i{i}: S1 launches {min(m1, default=0):.1f}-{max(m1, default=0):.1f} ({len(m1)}), hits {len(h1)} {h1} | "
              f"S2 launches +{min(m2, default=0):.1f}-+{max(m2, default=0):.1f} ({len(m2)}), hits {len(h2)} {h2}")
    print(f"  pooled: S1 times {spread(O1)}, hits/kill {spread(On1)}; S2 offsets {spread(O2)}, hits/kill {spread(On2)}; damage per hit {spread([a/1000 for a in amt])} k")
