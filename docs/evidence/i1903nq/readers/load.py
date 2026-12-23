#!/usr/bin/env python3
"""load.py DB OUT: both sides of every player as one pickle: damage (t, spell, amount, crit, target, boss entry or 0, killed, pet entry, buffs, unmitigated), casts (t, spell),
boss windows, deaths of members, auras."""
import os, sys, pickle, collections as C
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../i1903mw/readers'))
import abil
mpc = abil.mpc; BOSS = {241812: 'Hoardmonger', 244100: 'Sentinel', 246404: 'Nalorakk'}
out = {'ref': {}, 'ours': {}}
for rid, r, end in abil.refs():
    pl = r.players(); own = r.owner(); act, ab = r.master(); D = C.defaultdict(list); names = ab
    for e in mpc.ref_damage_events(r, 0, end):
        if e['type'] != 'damage' or e.get('targetID') in pl or e.get('targetID') in own: continue
        src = e.get('sourceID'); o = src if src in pl else own.get(src)
        if o not in pl: continue
        ent = act.get(e['targetID'], {}).get('gameID', 0)
        D[o].append((r.fs(e['timestamp']), e['abilityGameID'] if e['abilityGameID'] != 1 else 0, e.get('amount', 0) + e.get('absorbed', 0), e.get('hitType') == 2, (e['targetID'], e.get('targetInstance', 0)), ent, bool(e.get('overkill')), act.get(src, {}).get('gameID', 0) if src != o else 0, e.get('buffs') or '', e.get('unmitigatedAmount') or 0))
    cs = mpc.ref_player_casts(r, 0, end)
    au = C.defaultdict(list)
    try:
        for e in r.events('Buffs', 'Friendlies', 0, end, check=False):
            if e.get('targetID') in pl: au[e['targetID']].append((r.fs(e['timestamp']), e['type'], e['abilityGameID'], e.get('stack', 0)))
    except Exception as x: print(rid, 'no buffs', x)
    out['ref'][rid] = {pl[i]['spec']: dict(d=D[i], c=[(t, x) for t, x, _, _ in cs.get(i, [])], a=au.get(i, [])) for i in pl if pl[i].get('spec')}
    out.setdefault('names', {}).update({k: n for k, n in ab.items() if n})
    print(rid, end, {k: (len(v['d']), len(v['c']), len(v['a'])) for k, v in out['ref'][rid].items()}, flush=True)
db = mpc.Ours(sys.argv[1])
for P in db.parties():
    f = lambda t: (t - P.start) / 1000; X = {}
    for g, m in P.members.items():
        d = [(f(t), d.get('spell') or 0, d.get('amount') or 0, bool(d.get('crit')), d.get('target_guid'), d['target_entry'], bool(d.get('killed')), d.get('source_entry') or 0) for t, _, d in db.rows([g], 'damage', 'done', P.start, P.last, P.run) if d.get('target_entry') and not d.get('reflected')]
        a = [(f(t), d.get('what'), d.get('spell'), d.get('stacks') or 0) for t, _, d in db.rows([g], 'metrics', 'aura', P.start, P.last, P.run)]
        X[m['spec']] = dict(d=d, c=[(f(t), x) for t, x, _, _ in mpc.dedupe_casts(mpc.our_casts(P, g, P.start, P.last, ('rotation', 'heal', 'cooldown', 'kick')))], a=a, g=g)
    k = (P.run, getattr(P, 'suffix', None) or P.members[next(iter(P.members))].get('name', '')[-2:]); out['ours'][k] = X
    print(k, f(P.last), {s: (len(v['d']), len(v['c']), len(v['a'])) for s, v in X.items()}, flush=True)
pickle.dump(out, open(sys.argv[2], 'wb'))
