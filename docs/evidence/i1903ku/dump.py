#!/usr/bin/env python3
"""dump.py ID... : name, tooltip, effects, proc options, class options, labels, cooldown of spells in the client data, one block each."""
import re, sys
sys.path.insert(0, "/home/accoleon/wowmidnight/dev-tools/wowdb2")
import wowdb2
D = "/home/accoleon/wowmidnight/data/dbc/enUS"
want = {int(x) for x in sys.argv[1:]}
T = lambda t: wowdb2.open_table(t, directory=D)
def by(t):
    out = {}
    for r in T(t).records:
        k = r.parent_id
        if not k:
            k = r.get("SpellID")
        if k in want: out.setdefault(k, []).append(r.as_dict())
    return out
DUR = {r.id: r.as_dict() for r in T("SpellDuration").records}
names = T("SpellName"); S = T("Spell"); eff = by("SpellEffect")
def tab(t):
    try: return by(t)
    except Exception as e: print("!", t, e); return {}
opts, cls, lab, cd, cat, misc = tab("SpellAuraOptions"), tab("SpellClassOptions"), tab("SpellLabel"), tab("SpellCooldowns"), tab("SpellPower"), tab("SpellMisc")
def d(r):
    o = {}
    for k, v in r.items():
        if isinstance(v, (list, tuple)):
            if any(v): o[k] = '/'.join(f'{x:x}' if 'Mask' in k else str(x) for x in v)
        elif v not in (0, 0.0, None, ''): o[k] = f'{v & 0xffffffff:x}' if 'Mask' in k and isinstance(v, int) else round(v, 5) if isinstance(v, float) else v
    for k in ('SpellID', 'ID', 'DifficultyID', 'GroupSizeBasePointsCoefficient'): o.pop(k, None)
    return o
short = {'EffectBasePoints': 'bp', 'EffectAura': 'aura', 'Effect': 'eff', 'EffectAuraPeriod': 'period', 'EffectTriggerSpell': 'trig', 'EffectBonusCoefficient': 'sp', 'BonusCoefficientFromAP': 'ap', 'EffectChainTargets': 'chain'}
for i in sorted(want):
    try: n = names.id(i).get("Name")
    except Exception: n = '?'
    try: s = S.id(i); t = ' ## '.join(re.sub(r'\s+', ' ', (s.get(f) or '').replace('\\r\\n', ' ')) for f in ('Field2', 'Field3') if s.get(f))
    except Exception: t = ''
    print(f"== {i} {n}: {t[:700]}")
    for r in sorted((x for x in eff.get(i, []) if not x['DifficultyID']), key=lambda r: r['EffectIndex']):
        o = d(r); print('  e', o.pop('EffectIndex', 0), ' '.join(f"{short.get(k, k)}={v}" for k, v in o.items()))
    for nm, tb in (('proc', opts), ('class', cls), ('cd', cd), ('power', cat)):
        for r in tb.get(i, []): print('  ' + nm, d(r))
    for r in misc.get(i, []): print('  dur', {k: v for k, v in DUR.get(r.get('DurationIndex'), {}).items() if v and k != 'ID'}, 'attr', [f'{(r.get(f"Attributes{n}") or 0) & 0xffffffff:x}' for n in range(1, 16)])
    if i in lab: print('  labels', sorted(r.get('LabelID') for r in lab[i]))
