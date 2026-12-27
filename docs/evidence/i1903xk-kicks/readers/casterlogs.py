"""casterlogs.py: every Arc Lightning 1297778 and Lightning Bolt 1246687 of the Stormbound Mystics 245139 in the stored logs: how each cast ended (interrupted by which spell, at which second; stopped by a stun, knock,
grip; the caster's death; completed), how many Mystics were fighting, what a completed one struck, and the player buffs taken in the 4 s before it."""
from logbase import *
ARC, BOLT = 1297778, 1246687; NAME = {ARC: 'Arc Lightning', BOLT: 'Lightning Bolt'}
tot = collections.Counter(); at = collections.defaultdict(list); by = collections.Counter(); levels = {}; fights = []; gaps = collections.defaultdict(list); done = []; both = collections.Counter(); hits = []
for run in RUNS:
    try:
        L = Log(run); cast = L.ev('Casts', 'Enemies', None, None); kick = L.ev('Interrupts', 'Friendlies', None, None); take = L.ev('DamageTaken', 'Friendlies', None, None); own = L.ev('Casts', 'Friendlies', None, None)
        dmg = [e for e in L.ev('DamageDone', 'Friendlies', None, None) if e['type'] == 'damage' and L.ent(e.get('targetID')) == 245139]
    except Exception as x: print(run, 'not read', repr(x)[:100]); continue
    key = lambda e, w: (e.get(w + 'ID'), e.get(w + 'Instance') or 1); nm = lambda i: (L.ab.get(i) or {}).get('name', i) if isinstance(L.ab.get(i), dict) else L.ab.get(i) or i
    level = (L.r.record or {}).get('mythic_level'); levels[run] = level
    ev = collections.defaultdict(list); life = {}
    for e in cast:
        if L.ent(e.get('sourceID')) == 245139: ev[key(e, 'source')].append(e)
    for e in dmg:
        k = key(e, 'target'); t = L.t(e); life[k] = (min(life.get(k, (t, t))[0], t), max(life.get(k, (t, t))[1], t))
    n0 = collections.Counter(); rows = []
    for k, es in ev.items():
        es = sorted(es, key=lambda e: e['timestamp']); begins = [e for e in es if e['type'] == 'begincast' and e['abilityGameID'] in NAME]
        for i, b in enumerate(begins):
            t, s = L.t(b), b['abilityGameID']; until = L.t(begins[i + 1]) if i + 1 < len(begins) else t + 4
            end = next((e for e in es if e['type'] == 'cast' and e['abilityGameID'] == s and t < L.t(e) <= min(until, t + 4) + .05), None)
            cut = next((e for e in kick if key(e, 'target') == k and t <= L.t(e) <= min(until, t + 3.2)), None)
            others = sum(1 for o, (a, z) in life.items() if o != k and a - 2 <= t <= z)
            if cut: how, sec = 'interrupted', L.t(cut) - t; by[NAME[s], nm(cut['abilityGameID']), (lambda g: L.spec(g) if g in L.pl else '?')(L.ow.get(cut['sourceID'], cut['sourceID']))] += 1
            elif end: how, sec = 'completed', L.t(end) - t
            elif k in life and life[k][1] - t < 2.6: how, sec = 'died', life[k][1] - t
            else:
                how, sec = 'stopped', None
                near = [nm(e['abilityGameID']) for e in own if e['type'] == 'cast' and t - .3 <= L.t(e) <= t + 2.6 and nm(e['abilityGameID']) in ('Leg Sweep', 'Shockwave', 'Storm Bolt', 'Asphyxiate', 'Gorefiend\'s Grasp', 'Death Grip', 'Blinding Sleet', 'Capacitor Totem', 'Thunderstorm', 'Hammer of Justice', 'Incapacitating Roar', 'Mighty Bash', 'Typhoon', 'Ursol\'s Vortex', 'Kidney Shot', 'Blind', 'Paralysis', 'Ring of Peace', 'Dragon\'s Breath', 'Supernova', 'Blast Wave', 'Shadowfury', 'Intimidating Shout', 'Psychic Scream', 'Abomination Limb', 'Cheap Shot', 'Gouge', 'Holy Word: Chastise', 'Chaos Nova', 'Sigil of Silence', 'Sigil of Misery', 'Wing Buffet', 'Tail Swipe', 'Quaking Palm', 'War Stomp', 'Binding Shot', 'Solar Beam', 'Avenger\'s Shield')]
                for x in set(near) or {'none seen'}: by[NAME[s], 'stop: ' + str(x), '-'] += 1
            tot[NAME[s], how] += 1; n0[NAME[s], how] += 1; both[others, NAME[s], how] += 1
            if sec is not None: at[NAME[s], how].append(sec)
            struck = []
            if how == 'completed':
                te = L.t(end); struck = [(L.spec(e['targetID']), round(((e.get('amount') or 0) + (e.get('absorbed') or 0)) / max(1, e.get('maxHitPoints') or 1e9), 2), bool(e.get('overkill'))) for e in take if e['type'] == 'damage' and e['targetID'] in L.pl and e['abilityGameID'] == s and key(e, 'source') == k and -.1 <= L.t(e) - te < 1.5]
                hits.append((NAME[s], len(struck)))
            rows.append((t, k[1], NAME[s], how, sec, others, struck))
            if i + 1 < len(begins): gaps[NAME[s], how, NAME[begins[i + 1]['abilityGameID']]].append(until - t)
    print(f'== {run} +{level} Mystics {len(life)} {dict(("%s %s" % k, v) for k, v in sorted(n0.items()))}')
    print('   lives', sorted((round(a, 1), round(z, 1), k[1]) for k, (a, z) in life.items()))
    for r in sorted(rows):
        if r[2] == 'Arc Lightning' or r[3] == 'completed': print('   %.1f Mystic %s %s %s %s others %d struck %s' % (r[0], r[1], r[2], r[3], '-' if r[4] is None else '%.2f' % r[4], r[5], r[6]))
print('levels', levels); print('all', dict(tot))
for k in sorted(both): print('with', k[0], 'other Mystics:', k[1], k[2], both[k])
q = lambda v, p: sorted(v)[min(len(v) - 1, int(len(v) * p))]
for k, v in sorted(at.items()): print(k, 'second of the cast: n', len(v), 'p10 %.2f median %.2f p90 %.2f' % (q(v, .1), q(v, .5), q(v, .9)))
for k, v in sorted(gaps.items()): print('begin to next begin', k, 'n', len(v), 'p10 %.1f median %.1f p90 %.1f' % (q(v, .1), q(v, .5), q(v, .9)))
for k, v in by.most_common(): print(v, k)
print('members struck by a completed one', collections.Counter(hits))
