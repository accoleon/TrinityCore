"""extract.py OUT.pkl DB:RUN:LABEL ...: every +24 pull of The Hoardmonger, times in s from the pull: each Rotten Mushroom (grown, orders, who stepped on it and when, burst), each bellow, each member's health readings,
Toxic Spores 1234846 on each member (applied, ended, why), its own defensives, the raid cooldowns, deaths and the plan rows. The mushroom's growth is the first order's time and its remaining time less 12 s."""
import json, pickle, sqlite3, sys
BEL = (1234681, 1235125); SPORES, BURST, MUSH = 1234846, 1245593, 1234740
RAID = {97462: 'Rally', 98008: 'SLT', 108280: 'HTT', 114052: 'Ascendance'}
OWN = {108271: 'Astral', 118038: 'DbtS', 1966: 'Feint', 5277: 'Evasion', 31224: 'Cloak', 22812: 'Barkskin', 61336: 'SurvInst', 22842: 'FrenzReg', 5487: 'Bear', 115203: 'FortBrew', 1307578: 'Vessel', 386208: 'DefStance'}
SPEC = {'Viad': 'Tank', 'Kuko': 'Healer', 'Tufl': 'Feral', 'Tret': 'Arms', 'Saed': 'Outlaw'}
out = []
for a in sys.argv[2:]:
    db, run, lab = a.split(':'); run = int(run); c = sqlite3.connect(f'file:{db}?mode=ro', uri=True); level = {}
    for p, in c.execute("select payload from event where run_id=? and feature='run' and type='keystone'", (run,)):
        d = json.loads(p)
        if 'level' in d: level[d['instance_id']] = d['level']
    nth = {}
    for enc, inst, o, z, res in c.execute("select id,instance_id,opened_ms,ended_ms,result from encounter where run_id=? and encounter_id=3207 order by opened_ms", (run,)).fetchall():
        if level.get(inst) != 24 or not z: continue
        who = dict(c.execute('select guid,name from encounter_player where encounter=?', (enc,)).fetchall()); role = {g: SPEC.get(n[:4], n[:4]) for g, n in who.items()}; byname = {n: role[g] for g, n in who.items()}
        party = next(iter(who.values()))[-3:]; nth[party, inst] = nth.get((party, inst), 0) + 1; q = ','.join(map(str, who)); S = list(role.values())
        P = dict(lab=lab, party=party, nth=nth[party, inst], res=res, dur=(z - o) / 1000, M=S, hp={s: [] for s in S}, max={}, taken=[], spores=[], own=[], raid=[], died=[], mush={}, plan=[], landed=[], bel=[], boss=[], dmg=[])
        open_ = {}
        for t, g, f, y, p in c.execute(f"select t,guid,feature,type,payload from event where run_id=? and t between ? and ? and ((guid in({q}) and (type in('taken','died','cast_verified','cast_unverified') or feature='dispel' or (feature='heal' and type='done') or (type='aura' and payload like '%\"apply\"%') or (type='order' and payload like '%\"soak\"%') or (feature='damage' and type in('done','white')))) or type='cooldown_plan' or (feature='controller' and type='soak')) order by t", (run, o - 3000, z + 9000)):
            x = (t - o) / 1000; d = json.loads(p); s = role.get(g)
            if y == 'taken':
                P['hp'][s].append((x, d['hp'] / d['max_hp'])); P['max'][s] = d['max_hp']
                P['taken'].append((x, s, d['spell'], d['original'] / d['max_hp'], d.get('health_removed', d['damage']) / d['max_hp'], d['absorbed'] / d['max_hp'], d['hp'] / d['max_hp'], d['kind']))
                if d['spell'] in BEL and d['kind'] == 'spell' and x > 0:
                    if not P['bel'] or x - P['bel'][-1] > 15: P['bel'].append(x)
            elif y == 'died' and x > 0: P['died'].append((x, s))
            elif f == 'heal' and y == 'done':
                k = byname.get(d['target'])
                if k and d['target_max_hp']: P['hp'][k].append((x, d['target_hp'] / d['target_max_hp']))
            elif f == 'dispel' and d.get('aura') == SPORES:
                if y == 'applied': open_[g, d['app']] = len(P['spores']); P['spores'].append([s, x, None, ''])
                elif y == 'ended' and (g, d['app']) in open_: e = P['spores'][open_.pop((g, d['app']))]; e[2] = x; e[3] = d['why']
            elif y == 'aura' and d['spell'] in OWN: P['own'].append((x, s, OWN[d['spell']]))
            elif y.startswith('cast_') and f == 'rotation':
                if d['spell'] in RAID and not any(r[2] == RAID[d['spell']] and x - r[0] < 5 for r in P['raid']): P['raid'].append((x, s, RAID[d['spell']]))
                if d['spell'] in OWN: P['own'].append((x, s, OWN[d['spell']]))
                if d.get('target_entry') == 241812 and d.get('hp_to'): P['boss'].append((x, d['hp_to']))
            elif y == 'order' and d['kind'] == 'soak' and d['spell'] == MUSH and x > -1:
                m = P['mush'].setdefault(d['cast_id'], dict(grown=x + d['land_in_ms'] / 1000 - 12, orders=[], by=None, at=None))
                m['orders'].append((x, d['order_id'], byname.get(d['bot'], d['bot']), d['state'], d['reason'], d['distance']))
                if d['state'] == 'landed': m['by'] = byname.get(d['bot']); m['at'] = x
            elif f == 'controller' and y == 'soak' and d['spell'] == MUSH and d['cast_id'] in P['mush']:
                m = P['mush'][d['cast_id']]; m['touch'] = (x, d['hits'], d['unordered'])
            elif y == 'cooldown_plan' and d.get('instance') == inst: P['plan'].append((x, {k: v for k, v in d.items() if k not in ('instance', 'party')}))
            elif y in ('done', 'white') and s: P['dmg'].append((x, s, d.get('amount', d.get('original', 0)) or 0))
        for m in P['mush'].values():   # a member without an order stepped on it: the spores that began then
            if m['by'] is None and 'touch' in m and m['touch'][1]:
                e = min((e for e in P['spores']), key=lambda e: abs(e[1] - m['touch'][0]), default=None)
                if e and abs(e[1] - m['touch'][0]) < .1: m['by'] = e[0]; m['at'] = m['touch'][0]; m['un'] = True
        P['bursts'] = sorted({round(e[0], 1) for e in P['taken'] if e[2] == BURST and e[0] > 0})
        out.append(P)
pickle.dump(out, open(sys.argv[1], 'wb')); print(len(out), 'pulls', sum(len(P['mush']) for P in out), 'mushrooms', sum(len(P['bel']) for P in out), 'bellows')
