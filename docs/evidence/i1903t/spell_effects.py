#!/usr/bin/env python3
"""Print SpellEffect rows (effect, aura, base points, misc, trigger, class mask) for spell ids, loading DB2 once."""
import sys
sys.path.insert(0, '/home/accoleon/wowmidnight/dev-tools/wowdb2')
from wowdb2.db2 import DB2
eff = DB2.open('SpellEffect'); sn = DB2.open('SpellName').by_id
mis = DB2.open('SpellMisc'); aop = DB2.open('SpellAuraOptions'); cd = DB2.open('SpellCooldowns'); dur = DB2.open('SpellDuration').by_id
by = {}
for r in eff.records:
    by.setdefault(eff.parents.get(r.index, r.get('SpellID')) if hasattr(r, 'index') else r.get('SpellID'), []).append(r)
def parent(db, r):
    try: return r.parent_id
    except Exception: return r.get('SpellID')
by = {}
for r in eff.records: by.setdefault(parent(eff, r), []).append(r)
mi = {parent(mis, r): r for r in mis.records}
ao = {parent(aop, r): r for r in aop.records}
cdd = {parent(cd, r): r for r in cd.records}
for a in sys.argv[1:]:
    s = int(a)
    name = sn[s]['Name'] if s in sn else '?'
    m = mi.get(s); d = ''
    if m is not None:
        dr = dur.get(m.get('DurationIndex'))
        d = f" dur={dr.get('Duration') if dr else 0}"
    o = ao.get(s); oo = f" proc={o.get('ProcChance')}% charges={o.get('ProcCharges')} stack={o.get('CumulativeAura')} flags={o.get('ProcTypeMask')} icd={o.get('ProcCategoryRecovery')}" if o is not None else ''
    c = cdd.get(s); cc = f" cd={c.get('RecoveryTime')}/{c.get('CategoryRecoveryTime')}" if c is not None else ''
    print(f"== {s} {name}{d}{oo}{cc}")
    for r in sorted(by.get(s, []), key=lambda r: r.get('EffectIndex')):
        print(f"   e{r.get('EffectIndex')} eff={r.get('Effect')} aura={r.get('EffectAura')} bp={r.get('EffectBasePoints')} misc={r.field(25,0)}/{r.field(25,1)} trig={r.get('EffectTriggerSpell')} amp={r.get('EffectAmplitude')} mask={[hex(r.field(27,i)) for i in range(4)]} coef={r.get('EffectBonusCoefficient')} ap={r.get('BonusCoefficientFromAP')} tgt={r.field(28,0)}/{r.field(28,1)}")
