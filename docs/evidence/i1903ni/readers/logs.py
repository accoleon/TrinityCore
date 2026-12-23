"""logs.py OUT.pkl: every logged event of The Hoardmonger's fights in eight cached +24/+25 runs: damage taken (all fields), heals, casts, auras, the boss's casts."""
import os, sys, json, pickle
sys.path[:0] = [os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../i1903mg/readers')]
import gaps as G; mpc = G.mpc
SP = lambda s: 'Blood' if s.startswith('DeathKnight') else s.split('-')[-1]
cache = mpc.WclCache(mpc.runtime_root() / 'cache' / 'warcraftlogs'); OUT = []
for rid in ('26968381', '26582959', '26019547', '26976463', '27177711', '27217303', '27263458', '27596246'):
    try: r = mpc.resolve_ref(rid, cache)
    except mpc.Fail:
        d = json.load(open(f'/home/accoleon/wowmidnight/docs/reference/mplus/den-of-nalorakk/{rid}.json')); r = mpc.resolve_ref(f"{d['wcl']['report']}#{d['wcl']['fight']}", cache)
    pl = r.players(); end = r.fs(r.end_ms) if r.end_ms else 2400; act, ab = r.master(); dm = mpc.ref_player_damage(r, 0, end)
    ts = [x[0] for v in dm.values() for x in v if act[int(x[5].split('.')[0])].get('name') == 'The Hoardmonger']
    lo, hi = min(ts), max(ts)
    row = dict(run=rid, level=getattr(r, 'level', None), lo=lo, hi=hi, spec={g: SP(i['spec']) for g, i in pl.items()}, ab=ab)
    def ev(k, hs):
        try: return [dict(e, t=r.fs(e['timestamp']) - lo) for e in r.events(k, hs, 0, end, check=False) if lo - 2 <= r.fs(e['timestamp']) <= hi + 2]
        except Exception as x: print(rid, k, hs, str(x)[:120]); return []
    row['taken'] = ev('DamageTaken', 'Friendlies'); row['bcast'] = [e for e in ev('Casts', 'Enemies') if act.get(e.get('sourceID'), {}).get('name') == 'The Hoardmonger']
    row['heal'] = ev('Healing', 'Friendlies'); row['cast'] = ev('Casts', 'Friendlies'); row['debuff'] = ev('Debuffs', 'Friendlies'); row['buff'] = ev('Buffs', 'Friendlies'); row['dispel'] = ev('Dispels', 'Friendlies'); row['deaths'] = ev('Deaths', 'Friendlies')
    print(rid, row['level'], round(hi - lo), sorted(row['spec'].values()), {k: len(v) for k, v in row.items() if isinstance(v, list)}); OUT.append(row)
    if len(OUT) == 1:
        for k in ('taken', 'heal', 'cast', 'debuff'): print(k, row[k][:1])
pickle.dump(OUT, open(sys.argv[1], 'wb'))
