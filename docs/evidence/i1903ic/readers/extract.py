"""extract.py OUT.pkl DB:RUN[,RUN] ...: the +24 first and later pulls of The Hoardmonger as compact records (times in s from the pull): damage taken, deaths,
raid and personal cooldown casts, group cooldown orders, plan rows, the boss's health, for the other readers of this directory."""
import json, os, pickle, sqlite3, sys
SPEC = {'Viad': 'Brew', 'Kuko': 'Resto', 'Tufl': 'Feral', 'Tret': 'Arms', 'Saed': 'Outlaw'}
RAID = {97462: 'Rally', 98008: 'SLT', 108280: 'HTT'}
OWN = {108271: 'Astral', 118038: 'DbtS', 1966: 'Feint', 5277: 'Evasion', 31224: 'Cloak', 22812: 'Barkskin', 61336: 'SurvInst', 22842: 'FrenzReg', 115203: 'FortBrew', 114052: 'Ascendance',
       114051: 'Ascendance', 5394: 'HST', 157153: 'Cloudburst', 1218047: 'Stormstream', 108281: 'AncGuid', 198103: 'EarthEle', 108270: 'Bulwark', 202168: 'Impending', 185311: 'Vial'}
out = []
for a in sys.argv[2:]:
    db, runs = a.split(':'); tag = os.path.basename(db).split('.')[0]
    c = sqlite3.connect(f"file:{db}?mode=ro", uri=True)
    for run in map(int, runs.split(',')):
        level = {}
        for p, in c.execute("select payload from event where run_id=? and feature='run' and type='keystone'", (run,)):
            d = json.loads(p)
            if 'level' in d: level[d['instance_id']] = d['level']
        seen = {}
        for enc, inst, o, z, res in c.execute("select id,instance_id,opened_ms,ended_ms,result from encounter where run_id=? and name like '%Hoard%' order by opened_ms", (run,)).fetchall():
            if level.get(inst) != 24 or not z: continue
            who = {g: n for g, n in c.execute("select guid,name from encounter_player where encounter=?", (enc,))}
            M = {g: SPEC.get(n[:4], n[:4]) for g, n in who.items()}; party = next(iter(who.values()))[-2:]
            seen[party, inst] = seen.get((party, inst), 0) + 1
            q = ','.join(map(str, M)); P = dict(tag=tag, run=run, enc=enc, party=party, nth=seen[party, inst], res=res, dur=(z - o) / 1000, M=M, taken=[], died=[], raid=[], own=[], order=[], plan=[], boss=[], power=[], heal=[])
            boss = c.execute("select max_health from encounter_target where encounter=? and entry=241812", (enc,)).fetchone(); P['bossmax'] = boss and boss[0]
            for t, g, f, y, p in c.execute(f"select t,guid,feature,type,payload from event where run_id=? and guid in({q}) and t between ? and ? and (type in('taken','died','cast','cast_verified','cast_unverified','power') or (type='aura' and payload like '%\"apply\"%') or (feature='heal' and type='done'))", (run, o - 200000, z + 3000)):
                x = (t - o) / 1000; d = json.loads(p); s = M[g]
                if y == 'taken' and x > -12: P['taken'].append((x, s, d['spell'], d['original'], d['damage'], d['absorbed'], d.get('health_removed', d['damage']), d['hp'], d['max_hp'], d['source_entry'], d['kind']))
                elif y == 'died' and x > 0: P['died'].append((x, s, d.get('mana_before')))
                elif y == 'power' and d['encounter'] == enc and d['mana_max']: P['power'].append((d['at'], s, d['mana'] / d['mana_max']))
                elif f == 'heal' and y == 'done' and x > 0: P['heal'].append((x, s, d['spell'], d['effective'], d['overheal'], d['absorbed']))
                elif y == 'aura' and d.get('spell') in OWN: P['own'].append((x, s, OWN[d['spell']]))
                elif y.startswith('cast') and f != 'heal':
                    sp = d.get('spell')
                    if sp in RAID: P['raid'].append((x, s, RAID[sp], d.get('line')))
                    elif sp in OWN: P['own'].append((x, s, OWN[sp]))
                    if y == 'cast_verified' and d.get('target_entry') == 241812 and d.get('hp_to'): P['boss'].append((x, d['hp_to']))
            for t, y, p in c.execute("select t,type,payload from event where run_id=? and t between ? and ? and ((feature='cooldown_plan' or type='cooldown_plan') or (type='order' and payload like '%\"group_cooldown\"%'))", (run, o - 3000, z + 1000)):
                x = (t - o) / 1000; d = json.loads(p)
                if y == 'cooldown_plan' and d.get('instance') == inst: P['plan'].append((x, d))
                elif y == 'order' and d['bot'].endswith(party): P['order'].append((x, d))
            for k in ('taken', 'died', 'raid', 'own', 'boss', 'plan', 'order'): P[k].sort(key=lambda e: e[0])
            out.append(P)
pickle.dump(out, open(sys.argv[1], 'wb')); print(len(out), 'pulls')
