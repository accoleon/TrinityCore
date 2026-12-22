"""One line per spell effect from DB2.  usage: spell_brief.py SPELL ..."""
import sys
sys.path.insert(0, '/home/accoleon/wowmidnight/dev-tools/wowdb2')
from wowdb2 import open_table
D = '/home/accoleon/wowmidnight/data/dbc/enUS'; want = list(map(int, sys.argv[1:]))
name = {r.get('ID'): r.get('Name_lang') or r.get('Name') for r in open_table('SpellName', directory=D).records if r.get('ID') in want}
E = {}
for r in open_table('SpellEffect', directory=D).records:
    s = r.get('SpellID')
    if s in want and not r.get('DifficultyID'):
        E.setdefault(s, []).append('e%d:E%d A%d v%g ap%g per%d trig%d m%d/%d r%d/%d t%d/%d mask%x/%x/%x/%x' % tuple([r.get(k) or 0 for k in ('EffectIndex', 'Effect', 'EffectAura')] + [r.get('EffectBasePoints') or 0, r.get('BonusCoefficientFromAP') or 0] + [r.get(k) or 0 for k in ('EffectAuraPeriod', 'EffectTriggerSpell', 'EffectMiscValue1', 'EffectMiscValue2', 'EffectRadiusIndex1', 'EffectRadiusIndex2', 'ImplicitTarget1', 'ImplicitTarget2', 'EffectSpellClassMask1', 'EffectSpellClassMask2', 'EffectSpellClassMask3', 'EffectSpellClassMask4')]))
for s in want: print(s, name.get(s), '|', ' ; '.join(sorted(E.get(s, []))))
