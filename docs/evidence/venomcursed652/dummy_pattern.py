#!/usr/bin/env python3
"""item 652: census of the DUMMY(aura 4)+TriggerSpell -> zero-valued stat buff pattern in the client DB2.

Run from the root checkout (read-only): python3 -I <this> /home/accoleon/wowmidnight/dev-tools/wowdb2 > out.tsv
Prints a summary on stderr and one TSV row per pattern spell on stdout.
"""
import collections
import sys

sys.path.insert(0, sys.argv[1])
from wowdb2 import DB2  # noqa: E402

STAT_AURAS = {29: "MOD_STAT", 189: "MOD_RATING", 99: "MOD_ATTACK_POWER", 13: "MOD_DAMAGE_DONE",
              465: "MOD_BONUS_ARMOR", 471: "MOD_VERSATILITY", 22: "MOD_RESISTANCE", 137: "MOD_TOTAL_STAT_PERCENTAGE"}
APPLY_AURA = 6

eff = DB2.open("SpellEffect").find()
by_spell = collections.defaultdict(list)
for r in eff:
    if r.get("DifficultyID") == 0:
        by_spell[r.get("SpellID")].append(r)

misc = {r.get("SpellID"): r for r in DB2.open("SpellMisc").find() if r.get("DifficultyID") == 0}
opts = {r.get("SpellID"): r for r in DB2.open("SpellAuraOptions").find() if r.get("DifficultyID") == 0}
names = DB2.open("SpellName")

item_spells = set()
item_effects = {r.id: r.get("SpellID") for r in DB2.open("ItemEffect").find()}
for r in DB2.open("ItemEffect").find():
    item_spells.add(r.get("SpellID"))
bonus_spells = set()
for r in DB2.open("ItemBonus").find(Type=23):
    sid = item_effects.get(r.get("Value1"))
    if sid:
        bonus_spells.add(sid)


def attr(spell, idx, bit):
    m = misc.get(spell)
    if not m:
        return False
    return bool(m.get("Attributes%d" % (idx + 1)) & bit)


dummy_trigger = 0
pattern = []
for spell, effects in by_spell.items():
    trig = [e for e in effects if e.get("Effect") == APPLY_AURA and e.get("EffectAura") == 4 and e.get("EffectTriggerSpell")]
    if not trig:
        continue
    dummy_trigger += 1
    for d in trig:
        t = d.get("EffectTriggerSpell")
        teff = [e for e in by_spell.get(t, []) if e.get("Effect") == APPLY_AURA and e.get("EffectAura") in STAT_AURAS]
        if not teff:
            continue
        if any(e.get("EffectBasePoints") or e.get("Coefficient") for e in teff):
            continue
        valued = [e for e in effects if e.get("Effect") == APPLY_AURA and (e.get("Coefficient") or e.get("EffectBasePoints"))]
        scaling = sorted({e.get("ScalingClass") for e in valued})
        o = opts.get(spell)
        pattern.append(dict(
            spell=spell, name=(names.id(spell).get("Name") if names.id(spell) else ""), trigger=t,
            item="bonus" if spell in bonus_spells else ("item" if spell in item_spells else "other"),
            src_effects=len(effects), src_valued=len(valued), dst_stat_effects=len(teff),
            scaling=",".join(map(str, scaling)), ppm=(o.get("SpellProcsPerMinuteID") if o else 0),
            proc_from_procs=attr(spell, 3, 0x04000000), passive=attr(spell, 0, 0x40)))

items = [p for p in pattern if p["item"] != "other"]
sub = [p for p in pattern if p["scaling"] == "-7" and p["src_valued"] >= 2]
print("dummy aura effects with a TriggerSpell (spells): %d" % dummy_trigger, file=sys.stderr)
print("dummy-trigger spells: %d (items %d, other %d)" % (len(pattern), len(items), len(pattern) - len(items)), file=sys.stderr)
print("  item via ItemBonus type 23: %d" % sum(p["item"] == "bonus" for p in pattern), file=sys.stderr)
print("  ScalingClass -7 with >=2 valued effects: %d (items %d)" % (len(sub), sum(p["item"] != "other" for p in sub)), file=sys.stderr)
print("  no valued effect at all on the source: %d" % sum(p["src_valued"] == 0 for p in pattern), file=sys.stderr)
print("  ppm-driven: %d, CAN_PROC_FROM_PROCS: %d" % (sum(bool(p["ppm"]) for p in pattern), sum(p["proc_from_procs"] for p in pattern)), file=sys.stderr)
cols = list(pattern[0].keys()) if pattern else []
print("\t".join(cols))
for p in sorted(pattern, key=lambda p: p["spell"]):
    print("\t".join(str(p[c]) for c in cols))
