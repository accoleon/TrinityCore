#!/usr/bin/env python3
"""Holy Paladin table per copy: raw/effective ratio against the own reference player, the copy's spec-sum raw ratio,
casts per minute ours/ref of the named spells, Light of Dawn hits per cast, active time, mana at the end of the pull.
usage: hpsum.py DB DIR LAB:ENC:REFJSON ... (reads DIR/<LAB>-rawheal.json written by rawheal.py)"""
import json, sqlite3, sys, collections
db, d = sys.argv[1], sys.argv[2]
con = sqlite3.connect('file:%s?mode=ro' % db, uri=True)
SP = [(20473, 'HolyShock'), (85222, 'LoD'), (156322, 'EtFlame'), (85673, 'WoG'), (415091, 'SotR'), (82326, 'HolyLt'), (19750, 'FoL'),
      (275773, 'Judgm'), (1241413, 'HoW'), (375576, 'DivToll'), (31884, 'AvWrath'), (200025, 'BoVirtue')]
alias = {53563: 200025}
copies = []
for arg in sys.argv[3:]:
    lab, enc, refjson = arg.split(':'); enc = int(enc)
    raw = json.load(open(f'{d}/{lab}-rawheal.json'))
    ref = {p['name']: p for p in json.load(open(refjson))['players']}
    o, e = con.execute('select opened_ms, ended_ms from encounter where id=?', (enc,)).fetchone(); dur = (e - o) / 1000
    sum_o = sum_r = 0
    for name, b in raw['bots'].items():
        if b['spec'] != 'Paladin-Holy': continue
        sum_o += b['raw_per_s']; sum_r += b['ref_raw_per_s']
        g, act = con.execute('select guid, active_ms from encounter_player where encounter=? and name=?', (enc, name)).fetchone()
        casts = collections.Counter({alias.get(s, s): h for s, h in con.execute("select spell, sum(hits) from encounter_spell where encounter=? and guid=? and kind='cast' group by spell", (enc, g))})
        lod_hits = con.execute("select sum(hits) from encounter_spell where encounter=? and guid=? and spell=85222 and kind='heal'", (enc, g)).fetchone()[0] or 0
        r = con.execute("select payload from event where feature='pull' and type='power' and guid=? and json_extract(payload,'$.encounter')=? and json_extract(payload,'$.at')='end'", (g, enc)).fetchone()
        mana = None
        if r:
            p = json.loads(r[0]); mana = 100.0 * p['mana'] / p['mana_max'] if p.get('mana_max') else None
        rp = ref[b['ref']]; rdur = raw['ref_duration_s']; rc = {int(k): v['n'] for k, v in rp['cast_counts'].items()}
        print(f"{lab:6} {name:13} ref {b['ref']:15} raw {b['raw_per_s']/1e3:6.1f}/{b['ref_raw_per_s']/1e3:6.1f} = {b['raw_per_s']/b['ref_raw_per_s']:.2f}  eff {b['eff_per_s']/b['ref_eff_per_s']:.2f}  "
              f"active {act/1000:5.1f}/{dur:5.1f} s ({100*act/1000/dur:3.0f}%; ref {rp['active_s']:.0f}/{rdur:.0f})  mana end {mana if mana is None else round(mana,1)}%  LoD hits/cast {lod_hits/casts[85222] if casts[85222] else 0:.1f}")
        print('        casts/min ours/ref: ' + '  '.join(f"{n} {60*casts[s]/dur:.1f}/{60*rc.get(s,0)/rdur:.1f}" for s, n in SP))
    copies.append((lab, sum_o / sum_r))
    print(f"{lab:6} copy spec-sum raw ratio {sum_o/1e3:.1f}/{sum_r/1e3:.1f} = {sum_o/sum_r:.2f}\n")
vals = sorted(v for _, v in copies)
m = vals[len(vals)//2] if len(vals) % 2 else (vals[len(vals)//2-1] + vals[len(vals)//2]) / 2
print('copies:', ', '.join(f'{l} {v:.2f}' for l, v in copies), f'| median {m:.2f} worst-low {vals[0]:.2f} worst-high {vals[-1]:.2f} | all in 0.80-1.25: {all(0.8 <= v <= 1.25 for v in vals)}')
