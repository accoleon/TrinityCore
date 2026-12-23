#!/usr/bin/env python3
"""side.py OUT.pkl DB[:RUNS] [BLOOD LOG RUN IDS]: the Blood Death Knight's damage, casts, heals and damage taken of the logs and of our parties, in one pickle for split.py."""
import sys, pickle
sys.dont_write_bytecode = True
sys.path.insert(0, __file__.rsplit('/docs/evidence', 1)[0] + '/docs/evidence/i1903mw/readers')
import abil
mpc = abil.mpc; SPEC = 'DeathKnight-Blood'; out = {}
for rid, r, end in abil.refs((sys.argv[3] if len(sys.argv) > 3 else '26968381,22980036').split(',')):
    pl = r.players(); own = r.owner(); act, ab = r.master(); i = next(a for a, p in pl.items() if p['spec'] == SPEC); fr = set(pl) | set(own)
    dm = [(r.fs(e['timestamp']), 0 if e.get('abilityGameID') == 1 else e.get('abilityGameID'), e.get('amount', 0) + e.get('absorbed', 0), act.get(e['sourceID'], {}).get('gameID', 0) if e['sourceID'] != i else 0,
           e.get('hitType') == 2, f"{e['targetID']}.{e.get('targetInstance', 0)}", bool(e.get('overkill')), act.get(e['targetID'], {}).get('gameID', 0))
          for e in mpc.ref_damage_events(r, 0, end) if e['type'] == 'damage' and (e.get('sourceID') == i or own.get(e.get('sourceID')) == i) and e.get('targetID') not in fr]
    cs = [(t, x) for t, x, _, _ in mpc.ref_player_casts(r, 0, end).get(i, [])]
    out['log ' + rid] = {'dm': dm, 'cs': cs, 'names': {k: v for k, v in ab.items() if v}}
o = mpc.Ours(sys.argv[2])
for P in o.parties(0):
    for g, m in P.members.items():
        if m['spec'] != SPEC: continue
        f = lambda t: (t - P.start) / 1000
        dm = [(f(t), d.get('spell') or 0, d.get('amount') or 0, d.get('source_entry') or 0, bool(d.get('crit')), d.get('target_guid', ''), bool(d.get('killed')), d['target_entry'])
              for t, _, d in o.rows([g], 'damage', 'done', P.start, P.last, P.run) if d.get('target_entry') and not d.get('reflected')]
        cs = [(f(t), x) for t, x, _, _ in mpc.dedupe_casts(mpc.our_casts(P, g, P.start, P.last, ('rotation', 'heal', 'cooldown', 'kick')))]
        out[f'+{P.level} {P.label}'] = {'dm': dm, 'cs': cs, 'guid': g, 'start': P.start, 'last': P.last}
pickle.dump(out, open(sys.argv[1], 'wb'))
for k, v in out.items(): print(k, len(v['dm']), len(v['cs']), round(v['dm'][-1][0]))
