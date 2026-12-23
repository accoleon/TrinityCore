#!/usr/bin/env python3
"""modifiers.py SPELL...: the DB2 spell effects whose class mask or label covers a spell, with aura type, misc value and points."""
import sys, os, pickle
sys.path.insert(0, '/home/accoleon/wowmidnight/dev-tools/wowdb2')
import wowdb2
C = '/tmp/i1903mw-modifiers.pickle'
if os.path.exists(C): eff, cls, lab, names = pickle.load(open(C, 'rb'))
else:
    o = lambda t: wowdb2.open_table(t, directory='/home/accoleon/wowmidnight/data/dbc/enUS').records
    eff = [(r['SpellID'], r['EffectIndex'], r['EffectAura'], r['EffectMiscValue1'], r['EffectMiscValue2'], r['EffectBasePoints'], [r[f'EffectSpellClassMask{i}'] for i in (1, 2, 3, 4)], r['Effect']) for r in o('SpellEffect')]
    cls = {r['SpellID']: (r['SpellClassSet'], [r[f'SpellClassMask{i}'] for i in (1, 2, 3, 4)]) for r in o('SpellClassOptions')}
    lab = {}
    for r in o('SpellLabel'): lab.setdefault(r['SpellID'], set()).add(r['LabelID'])
    names = {r.id: r['Name'] for r in o('SpellName')}; pickle.dump((eff, cls, lab, names), open(C, 'wb'))
for s in map(int, sys.argv[1:]):
    fam, mask = cls.get(s, (0, [0] * 4)); l = lab.get(s, set())
    print(f"== {s} {names.get(s)} family {fam} mask {[hex(m & 0xffffffff) for m in mask]} labels {sorted(l)}")
    for sp, i, aura, m1, m2, pts, em, _ in eff:
        hit = 'mask' if fam and cls.get(sp, (0,))[0] == fam and any(a & b for a, b in zip(em, mask)) else f'label {m2}' if aura in (218, 219, 537, 538) and m2 in l else ''
        if hit: print(f"   {sp:8d} {str(names.get(sp))[:36]:36s} effect {i:2d} aura {aura:3d} misc {m1:3d} points {pts:g} {hit}")
