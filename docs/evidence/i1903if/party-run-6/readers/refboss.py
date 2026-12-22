"""The reference's Arms at The Hoardmonger."""
import json
exec(open('ref.py').read().split("D = []")[0])
rec = json.loads((ROOT / 'docs/reference/mplus/den-of-nalorakk/26582959.json').read_text()); p = next(p for p in rec['pulls'] if p['wow_encounter_id'] == 3207); lo, hi = p['fight_start_s'], p['fight_end_s']; dur = hi - lo
arms = next(g for g, v in spec.items() if v == 'Arms')
tg = {i for i, a in act.items() if a.get('name') == 'The Hoardmonger'}
d = sum(e.get('amount', 0) + e.get('absorbed', 0) for e in mpc.ref_damage_events(r, lo, hi) if e['type'] == 'damage' and e.get('sourceID') == arms and e.get('targetID') in tg)
c = [e['abilityGameID'] for e in r.events('Casts', 'Friendlies', lo, hi) if e['type'] == 'cast' and e.get('sourceID') == arms]
up = sum(1 for e in r.events('Buffs', 'Friendlies', 0, hi, check=False) if e.get('abilityGameID') == 1269391 and e['type'] == 'applybuff' and e.get('targetID') == arms and lo <= r.fs(e['timestamp']) <= hi)
print('boss', round(dur), 's; Arms on boss kdps', round(d / dur / 1e3), 'MS/min', round(60 * c.count(12294) / dur, 1), 'Heroic/min', round(60 * c.count(1269383) / dur, 1), 'upgrades/min', round(60 * up / dur, 2), 'bladestorm', c.count(446035))
ev = r.events('Buffs', 'Friendlies', lo - 5, hi, check=False)
import collections
print(len(ev), collections.Counter((e['type']) for e in ev if e.get('abilityGameID') == 1269391), collections.Counter(e.get('targetID') == arms for e in ev if e.get('abilityGameID') == 1269391))
