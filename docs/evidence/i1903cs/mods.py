"""List the monk (SpellClassSet 53) spell effects whose class mask touches a target spell, and the spell-label
modifiers naming one of its labels. usage: mods.py SPELL [SPELL...]"""
import sys
sys.path.insert(0, '/home/accoleon/wowmidnight/dev-tools/wowdb2')
import wowdb2
eff = wowdb2.open_table("SpellEffect")
opts = wowdb2.open_table("SpellClassOptions")
names = wowdb2.open_table("SpellName")
labels = wowdb2.open_table("SpellLabel")
def nm(s):
    r = names.by_id.get(s); return r["Name"] if r else '?'
opt = {r["SpellID"]: r for r in opts.by_id.values()}
def omask(r): return [r[f"SpellClassMask{i}"] or 0 for i in (1, 2, 3, 4)]
labs_of = {}
for r in labels.by_id.values():
    labs_of.setdefault(r.parent_id, set()).add(r["LabelID"])
rows = []
for r in eff.by_id.values():
    rows.append((r.parent_id, r["EffectIndex"], r["EffectAura"], r["Effect"], r["EffectMiscValue1"], r["EffectMiscValue2"],
                 r["EffectBasePoints"], [r[f"EffectSpellClassMask{i}"] or 0 for i in (1, 2, 3, 4)]))
for t in map(int, sys.argv[1:]):
    mask = omask(opt[t]) if t in opt else [0] * 4
    labs = labs_of.get(t, set())
    print(f"== {t} {nm(t)} mask={mask} labels={sorted(labs)}")
    for sp, idx, aura, effect, m1, m2, bp, m in rows:
        hit = any(a & b for a, b in zip(m, mask))
        if hit and (sp not in opt or opt[sp]["SpellClassSet"] != 53):
            hit = False
        lab = aura in (218, 219, 535, 536, 537, 538) and (m2 in labs)
        if hit or lab:
            print(f"  {sp} {nm(sp)} eff{idx} effect={effect} aura={aura} misc={m1},{m2} bp={bp}{' LABEL' if lab else ''}")
