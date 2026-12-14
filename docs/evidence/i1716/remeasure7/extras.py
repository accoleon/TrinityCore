#!/usr/bin/env python3
"""Per-copy healer table (raw healing per second, effective ratio, end-of-pull mana from Encounter.pull.power) and active time of the failing specs.
usage: extras.py SQLITE > extras.txt (run from this directory; reads <lab>-rawheal.json and <lab>-ref-players.txt)"""
import json, re, sqlite3, sys, statistics
db = sqlite3.connect(f"file:{sys.argv[1]}?mode=ro", uri=True)
COPIES = {'c-x-a':3,'c-x-b':6,'c-y-a':2,'c-y-b':9,'d-p-a':1,'d-p-b':8,'d-q-a':4,'d-q-b':5}
HEAL = ('Druid-Restoration','Shaman-Restoration','Paladin-Holy','Priest-Holy','Priest-Discipline','Monk-Mistweaver')
FAIL = ('DeathKnight-Frost','DemonHunter-Devourer','Paladin-Holy','Priest-Holy')
print('Healers per copy: raw healing per second (effective + overheal + absorbs) ours / reference player, ratio; effective ratio (diagnostic); mana at the end of the pull (Encounter.pull.power, percent of max)')
print(f'{"spec":18}{"bot":14}{"copy":7}{"raw k/s":>9}{"ref k/s":>9}{"raw ratio":>10}{"eff ratio":>10}{"mana end %":>11}')
per = {}
for lab, enc in COPIES.items():
    rw = json.load(open(f'{lab}-rawheal.json'))['bots']
    mana = {}
    for guid, name in db.execute('select guid, name from encounter_player where encounter=?', (enc,)):
        r = db.execute("select payload from event where feature='pull' and type='power' and guid=? and json_extract(payload,'$.encounter')=? and json_extract(payload,'$.at')='end'", (guid, enc)).fetchone()
        if r:
            p = json.loads(r[0]); mana[name] = 100.0 * p['mana'] / p['mana_max'] if p.get('mana_max') else None
    for n, b in rw.items():
        if b['spec'] not in HEAL or 'ref_raw_per_s' not in b: continue
        ratio = b['raw_per_s'] / b['ref_raw_per_s']
        per.setdefault(b['spec'], []).append((lab, n, ratio))
        print(f'{b["spec"]:18}{n:14}{lab:7}{b["raw_per_s"]/1000:9.1f}{b["ref_raw_per_s"]/1000:9.1f}{ratio:10.2f}{b["eff_per_s"]/b["ref_eff_per_s"]:10.2f}{(mana.get(n) if mana.get(n) is not None else float("nan")):11.1f}')
print('\nBot-level ratio median per healer spec (diagnostic; the verdict is the per-copy spec sum in summary.txt)')
for sp, rs in sorted(per.items()):
    print(f'  {sp:20} bots {len(rs):2}  median {statistics.median(r[2] for r in rs):.2f}  min {min(r[2] for r in rs):.2f}  max {max(r[2] for r in rs):.2f}')
print('\nBreltok (Restoration Druid, the Keeper of the Grove bot) per copy (Yr#1 rosters only):')
for sp, rs in per.items():
    for lab, n, r in rs:
        if n.startswith('Breltok'): print(f'  {n:14}{lab:7}{r:.2f}')
print('\nRestoration Shaman per copy:')
for lab, n, r in per.get('Shaman-Restoration', []): print(f'  {n:14}{lab:7}{r:.2f}')
print('\nActive time of the failing specs, ours s / reference s (per bot, per copy)')
for lab in COPIES:
    for f in (f'{lab}-ref-players.txt', f'{lab}-rep-ref-players.txt'):
        try: t = open(f).read()
        except OSError: continue
        sec = t.split('Each bot against its own reference player')[1]
        seen = set()
        for m in re.finditer(r'^(\w+)\s+(\S+)\s+against (.+?)\s+\(item level.*?\n(?:.*\n)*?\s+active ([\d.]+) s / ([\d.]+) s', sec, re.M):
            n, spec, ref, a, ra = m.groups()
            if (n, spec) in seen: continue
            seen.add((n, spec))
            if spec in FAIL and ((spec == 'DemonHunter-Devourer') == f.endswith('rep-ref-players.txt')):
                print(f'  {spec:22}{n:14}{lab:7}{float(a):7.1f} / {float(ra):7.1f}  ({100*float(a)/float(ra):.0f}%)  ref {ref}' )
