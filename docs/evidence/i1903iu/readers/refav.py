"""refav.py: every fight of an Avatar of Determination in the stored +19 to +25 references. Seconds from its first contact: creatures fighting with it,
each Glacial Tomb volley (who is held, seconds to free, yards from the tank, the damage on tombs and on others in the first 4 s), each Pulverize
(finished or stopped, yards of each member from the Avatar at its end, hits), kicks, controls on the Avatar, group and tank cooldowns, deaths, the Avatar's end."""
import json, glob, collections, math, statistics as st
R = '/home/accoleon/wowmidnight-runtime/evidence/i1903hg/work/ref/ref_*.json'
CD = {108280: 'HTT', 98008: 'SLT', 97462: 'Rally', 114052: 'Ascend', 31821: 'AuraMastery', 115203: 'FortBrew', 322507: 'Celestial', 61336: 'SurvInst', 22812: 'Barkskin', 48792: 'IBF', 55233: 'VampBlood', 49028: 'DRW', 102558: 'Incarn', 50334: 'Berserk', 2825: 'Lust', 32182: 'Hero', 80353: 'Warp', 118038: 'DbtS', 5277: 'Evasion', 31224: 'Cloak', 642: 'Bubble', 1044: 'Freedom', 227847: 'Bladestorm', 446035: 'Bladestorm', 1856: 'Vanish', 108271: 'AstralShift', 196718: 'Darkness', 198589: 'Blur', 204018: 'Spellward', 1022: 'BoP'}
if __name__ == '__main__':
    TOT = collections.defaultdict(list); hits = collections.Counter(); volleys = 0
    for fn in sorted(glob.glob(R)):
        d = json.load(open(fn)); act = {a['id']: a for a in d['actors']}; sub = {i: a['subType'] for i, a in act.items() if a['type'] == 'Player'}; own = {i: a.get('petOwner') for i, a in act.items()}
        ab = {a['gameID']: a['name'] for a in d['abilities']} if isinstance(d['abilities'], list) else {}
        ev = sorted(d['events'], key=lambda e: e['timestamp']); t0 = d['t0']; pos = collections.defaultdict(list)
        for e in ev:
            if e.get('x') is None: continue
            w = (e['sourceID'], e.get('sourceInstance', 1)) if e.get('resourceActor') == 1 else (e.get('targetID'), e.get('targetInstance', 1)); pos[w].append((e['timestamp'], e['x'] / 100, e['y'] / 100))
        def P(w, t): return min(pos[w], key=lambda r: abs(r[0] - t))[1:] if pos[w] else None
        name = lambda i: act.get(i, {}).get('name', '?')
        first = {}; last = {}; died = {}
        for e in ev:
            if e['dt'] == 'DeathsE' and e['type'] == 'death': died[e['targetID'], e.get('targetInstance', 1)] = e['timestamp']
            for a, i, o in ((e.get('sourceID'), e.get('sourceInstance', 1), e.get('targetID')), (e.get('targetID'), e.get('targetInstance', 1), e.get('sourceID'))):
                if a in act and a not in sub and not own.get(a) and (o in sub or own.get(o) in sub) and e['type'] == 'damage': first.setdefault((a, i), e['timestamp']); last[a, i] = e['timestamp']
        for u in sorted((u for u in first if 'Avatar of Det' in name(u[0])), key=first.get):
            tg = first[u]; mel = collections.Counter(e['targetID'] for e in ev if e['dt'] == 'DamageTakenF' and e['abilityGameID'] == 1 and tg - 2e4 < e['timestamp'] < tg + 6e4 and e['targetID'] in sub)
            if not mel: continue
            tank = mel.most_common(1)[0][0]; end = died.get(u, last[u]); W = [e for e in ev if tg - 3000 <= e['timestamp'] <= end + 3000]; S = lambda t: round((t - tg) / 1000, 1)
            cr = [(S(first[v]), name(v[0]).split()[-1]) for v in first if tg - 45000 < first[v] < end and died.get(v, last[v]) > tg and name(v[0]) not in ('Glacial Tomb',)]
            taken = collections.Counter()
            print(f"+{d['level']} tag {round((tg - t0) / 1000)} s, Avatar dead after {S(end)} s, creatures alive with it {len(cr)}: {collections.Counter(n for s, n in cr)}"); TOT['end'].append(S(end)); TOT['n'].append(len(cr))
            tb = [e for e in W if e['dt'] == 'DebuffsF' and e['abilityGameID'] == 1241464 and e.get('sourceInstance', 1) == u[1]]; lt = -1e9
            for e in tb:
                if e['type'] != 'applydebuff' or e['timestamp'] - lt < 7000: continue
                t = lt = e['timestamp']; volleys += 1
                held = {x['targetID'] for x in tb if x['type'] == 'applydebuff' and 0 <= x['timestamp'] - t < 2500}; fr = {}
                for h in held: fr[h] = next(((x['timestamp'] - t) / 1000 for x in tb if x['type'] == 'removedebuff' and x['targetID'] == h and x['timestamp'] > t), 99)
                dm = [x for x in W if x['dt'] == 'DamageDoneF' and t <= x['timestamp'] < t + 4000]; a = sum(x['amount'] for x in dm if name(x['targetID']) == 'Glacial Tomb') / 4e6; b = sum(x['amount'] for x in dm if name(x['targetID']) != 'Glacial Tomb') / 4e6
                by = collections.Counter()
                for x in dm:
                    if name(x['targetID']) == 'Glacial Tomb': by[ab.get(x['abilityGameID'], x['abilityGameID'])] += x['amount'] / 1e6
                yd = {sub[m]: round(math.dist(P((m, 1), t), P((tank, 1), t))) for m in sub if P((m, 1), t)}
                TOT['held'].append(len(held)); TOT['allfree'].append(max(fr.values())); TOT['rate'].append((a, b))
                for h, x in fr.items(): TOT['T' if h == tank else 'H' if sub[h] in ('Shaman',) else 'D'].append(x)
                print(f"   TOMB {S(t)}: free after {({('T:' if h == tank else '') + sub[h]: round(x, 1) for h, x in fr.items()})} yd {yd} M/s tombs {a:.1f} others {b:.1f} by {[(k, round(v, 1)) for k, v in by.most_common(5)]}")
            for e in W:
                if e['dt'] == 'CastsE' and e['type'] == 'begincast' and e['abilityGameID'] == 1240280 and e.get('sourceInstance', 1) == u[1]:
                    t = e['timestamp']; fin = any(x['dt'] == 'CastsE' and x['type'] == 'cast' and x['abilityGameID'] == 1240280 and 0 < x['timestamp'] - t < 4600 for x in W)
                    c = P(u, t + 2000) or P((tank, 1), t); h = [(sub.get(x['targetID']), round(100 * (x['amount'] + x.get('absorbed', 0)) / (x.get('maxHitPoints') or 1.1e6))) for x in W if x['dt'] == 'DamageTakenF' and x['abilityGameID'] == 1240280 and 3000 < x['timestamp'] - t < 5200]
                    y = {('T:' if m == tank else '') + sub[m]: [round(math.dist(P((m, 1), t + k), c)) for k in (0, 1000, 2000, 3000, 4000)] for m in sub if pos[m, 1]}
                    TOT['pulv'].append(fin); TOT['hits'].append(len(h)); print(f"   PULVERIZE {S(t)}: {'finished' if fin else 'NOT finished'} hits {h} yd from the Avatar at 0 1 2 3 4 s {y}")
                    for m, v in y.items(): TOT['Pend ' + ('T' if m.startswith('T:') else 'other')].append(v[-1]); TOT['Pstart ' + ('T' if m.startswith('T:') else 'other')].append(v[0])
            k = [e for e in W if e['dt'] == 'InterruptsF' and e['type'] == 'interrupt']; print('   kicks', len(k), dict(collections.Counter(ab.get(e['extraAbilityGameID'], e['extraAbilityGameID']) for e in k)), '| on the Avatar', [(S(e['timestamp']), sub.get(e['sourceID']), ab.get(e['abilityGameID'])) for e in k if (e['targetID'], e.get('targetInstance', 1)) == u])
            print('   cooldowns', ' '.join(f"{S(e['timestamp']):.0f}:{CD[e['abilityGameID']]}" for e in W if e['dt'] == 'CastsF' and e['type'] == 'cast' and e['abilityGameID'] in CD), '| dead', [(S(e['timestamp']), sub.get(e['targetID'])) for e in W if e['dt'].startswith('Deaths') and e['targetID'] in sub])
            m = {i: next((x['maxHitPoints'] for x in W if x['dt'] == 'DamageTakenF' and x['targetID'] == i and x.get('maxHitPoints')), 1) for i in sub}
            for x in W:
                if x['dt'] == 'DamageTakenF' and x['targetID'] in sub: taken['tank' if x['targetID'] == tank else 'others', ab.get(x['abilityGameID'], x['abilityGameID'])] += 100 * (x['amount'] + x.get('absorbed', 0)) / m[x['targetID']]
            print('   taken, % of maximum health a second', [(k, round(v / max(1, S(end)), 1)) for k, v in taken.most_common(9)])
    print('volleys', volleys)
    for k, v in TOT.items():
        if k == 'rate': print('M/s on tombs, on others, median', st.median(a for a, b in v), st.median(b for a, b in v)); continue
        w = sorted(v); print(k, 'n', len(w), 'min', w[0], 'median', w[len(w) // 2], 'p90', w[int(.9 * len(w))], 'max', w[-1], 'sum', round(sum(w), 1))
