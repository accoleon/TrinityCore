#!/usr/bin/env python3
"""Major cooldowns per spec: the reference players' first cast (../boss-cooldowns/ref-first-casts.txt) against ours, and trash casts.
usage: cooldowns.py SQLITE > cooldowns.txt   (firstcast.py logic of ../boss-cooldowns over the eight counted encounters)"""
import json, re, sqlite3, sys, collections, statistics
B = '../boss-cooldowns'
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
spells = json.load(open(f'{B}/spells.json'))
SPEC = {104:"Druid-Guardian",73:"Warrior-Protection",270:"Monk-Mistweaver",256:"Priest-Discipline",65:"Paladin-Holy",251:"DeathKnight-Frost",
 70:"Paladin-Retribution",253:"Hunter-BeastMastery",62:"Mage-Arcane",71:"Warrior-Arms",1467:"Evoker-Devastation",72:"Warrior-Fury",
 102:"Druid-Balance",257:"Priest-Holy",258:"Priest-Shadow",64:"Mage-Frost",263:"Shaman-Enhancement",262:"Shaman-Elemental",63:"Mage-Fire",1480:"DemonHunter-Devourer",
 250:"DeathKnight-Blood",264:"Shaman-Restoration",105:"Druid-Restoration"}
GATED = {(104,102558),(104,50334),(73,107574),(270,325197),(270,322118),(270,443028),(270,322109),(256,10060),(65,31884),(251,279302),(251,1249658),(251,46585),
 (70,31884),(71,107574),(71,228920),(71,227847),(1467,375087),(1467,370553),(1467,357210),(72,1719),(72,107574),(102,194223),(102,391528),(258,10060),(258,228260)}
ALREADY = {(62,365350),(262,114050),(63,190319),(1480,1246167),(1480,1217605),(256,472433),(62,80353),(64,80353)}
COPIES = {'c-x-a':(3,'Qd8PDF6ZC7MtLWXG#22'),'c-x-b':(6,'Qd8PDF6ZC7MtLWXG#22'),'c-y-a':(2,'Qd8PDF6ZC7MtLWXG#22'),'c-y-b':(9,'Qd8PDF6ZC7MtLWXG#22'),
          'd-p-a':(1,'YrXcwT3CxzbGtPQg#1'),'d-p-b':(8,'YrXcwT3CxzbGtPQg#1'),'d-q-a':(4,'YrXcwT3CxzbGtPQg#1'),'d-q-b':(5,'YrXcwT3CxzbGtPQg#1')}
ref = {}
cur = None
for line in open(f'{B}/ref-first-casts.txt'):
    m = re.match(r"== (\S+)", line)
    if m: cur = m.group(1); continue
    m = re.match(r"\s+(\S+)#\d+\s+(.*)", line)
    if not m: continue
    for part in m.group(2).split("; "):
        nm, ts = re.match(r"(.*?) ([\d., ]+)$", part).groups()
        ref.setdefault((cur, m.group(1), nm), []).append(float(ts.split(",")[0]))
rows = collections.defaultdict(lambda: collections.defaultdict(list))  # (spec,name) -> code -> [(lab, bot, trash, first)]
for lab, (enc, code) in COPIES.items():
    mp, inst, opened, ended = db.execute("select map, instance_id, opened_ms, ended_ms from encounter where id=?", (enc,)).fetchone()
    for guid, name, spec in db.execute("select guid, name, spec from encounter_player where encounter=? order by spec, name", (enc,)):
        sp = spells.get(str(spec))
        if not sp: continue
        entry = db.execute("select min(t) from event where guid=? and map=? and t>=? and t<=?", (guid, mp, opened - 1200000, ended)).fetchone()[0] or opened
        for sid, sname in sp.items():
            ts = [t for (t,) in db.execute("select t from event where guid=? and feature='rotation' and type in ('cast_verified','cast_unverified') and json_extract(payload,'$.spell')=? and t>=? and t<=? order by t", (guid, int(sid), entry, ended))]
            pre = [t for t in ts if t < opened]; boss = [round((t - opened) / 1000, 1) for t in ts if t >= opened]
            rows[(SPEC.get(spec, str(spec)), sname)][code].append((lab, name, len(pre), boss[0] if boss else None, (spec,int(sid)) in GATED or (spec,int(sid)) in ALREADY))
print("MAJOR cooldowns (the sweep set: cooldown longer than about 60 s, waits for the boss fight); the other listed spells are diagnostics below")
print("spec | cooldown | reference first cast s (per reference player, Qd8 / Yr#1 reference) | ours first boss cast s per bot-copy (- = none) | trash casts, all copies")
tot = 0; oth = 0
for part in (True, False):
  if not part: print('\nOther listed cooldowns (30-60 s or ungated; trash use allowed)')
  for (sp, nm) in sorted(rows):
    for code in sorted(rows[(sp, nm)]):
        rs = rows[(sp, nm)][code]
        if rs[0][4] != part: continue
        if not any(r[2] or r[3] is not None for r in rs): continue
        rf = ref.get((code, sp, nm)) or []
        fs = [r[3] for r in rs if r[3] is not None]
        tr = sum(r[2] for r in rs)
        if part: tot += tr
        else: oth += tr
        print(f"{sp:22} | {nm:28} | {code[:4]} {', '.join(map(str, sorted(rf))) or 'not cast':14} | {', '.join('-' if r[3] is None else str(r[3]) for r in rs):44} | median {round(statistics.median(fs),1) if fs else '-'} | trash {tr}")
print(f"\ntrash casts of major cooldowns, all copies: {tot}; of the other listed spells: {oth}")
