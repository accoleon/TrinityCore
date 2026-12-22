#!/usr/bin/env python3
"""Every ADD_FLAT_MODIFIER (107) / ADD_PCT_MODIFIER (108) effect in client data whose class mask covers a spell, grouped
by SpellModOp. usage: mods_on.py SPELL_ID [OPS] - OPS defaults to the damage ops 0 (HealingAndDamage), 3 (PointsIndex0),
8 (Points), 22 (PeriodicHealingAndDamage), 24 (BonusCoefficient)."""
import sys
from collections import defaultdict
from pathlib import Path
ROOT = Path("/home/accoleon/wowmidnight")
sys.path.insert(0, str(ROOT / "dev-tools" / "wowdb2"))
import wowdb2
D = str(ROOT / "data" / "dbc" / "enUS")
names = wowdb2.open_table("SpellName", directory=D).by_id
opts = wowdb2.open_table("SpellClassOptions", directory=D)
eff = wowdb2.open_table("SpellEffect", directory=D)
cls = {}
for rec in opts.records:
    r = rec.as_dict()
    cls[r["SpellID"]] = (r["SpellClassSet"], [r[f"SpellClassMask{i}"] for i in range(1, 5)])
sid = int(sys.argv[1])
ops = {int(x) for x in sys.argv[2].split(",")} if len(sys.argv) > 2 else {0, 3, 8, 22, 24}
fam, mask = cls[sid]
out = defaultdict(list)
for rec in eff.records:
    r = rec.as_dict()
    if r["Effect"] != 6 or r["EffectAura"] not in (107, 108) or r["EffectMiscValue1"] not in ops:
        continue
    owner = rec.parent_id
    if cls.get(owner, (None,))[0] != fam:
        continue
    em = [r[f"EffectSpellClassMask{i}"] for i in range(1, 5)]
    if any((a & b) for a, b in zip(em, mask)):
        n = names.get(owner)
        out[r["EffectMiscValue1"]].append((owner, n["Name"] if n else "?", r["EffectIndex"], r["EffectAura"], r["EffectBasePoints"]))
for op in sorted(out):
    print(f"op {op}:")
    for o in sorted(out[op]):
        print(f"  {o[0]:>8} {o[1]:<32} eff {o[2]} aura {o[3]} value {o[4]}")
