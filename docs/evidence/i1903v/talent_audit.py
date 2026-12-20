#!/usr/bin/env python3
"""Talent audit of a bot's build: every trait entry, spec spell and mastery -> spell, effects, script coverage.

usage: talent_audit.py TRAITS_TSV SPELL_SCRIPT_NAMES_TSV VALIDATE_LOG SPEC_ID

TRAITS_TSV is (traitConfigId, traitNodeId, traitNodeEntryId, rank) read from character_trait_entry after `saveall`;
SPELL_SCRIPT_NAMES_TSV the world DB's (spell_id, ScriptName); VALIDATE_LOG the boot's `did not pass Validate()` lines.
A spell is `script` when spell_script_names binds it, `VALIDATE-FAIL` when its script failed Validate(), `DUMMY-NO-SCRIPT`
when one of its effects is a dummy aura / dummy or script effect and nothing binds it (the core does nothing for that
effect), `core` otherwise (modifier, proc-trigger, stat auras the core implements). A `DUMMY-NO-SCRIPT` talent can still
be read by another spell's script (HasAura / GetAuraEffect): the `read-by` column lists spell_monk.cpp's references.
"""
import re, sys
from collections import defaultdict
from pathlib import Path

ROOT = Path("/home/accoleon/wowmidnight")
sys.path.insert(0, str(ROOT / "dev-tools" / "wowdb2"))
import wowdb2  # noqa: E402

D = str(ROOT / "data" / "dbc" / "enUS")
SCRIPT_AURAS = {4: "DUMMY", 226: "PERIODIC_DUMMY"}
SCRIPT_EFFECTS = {3: "DUMMY", 77: "SCRIPT_EFFECT"}


def tsv(path):
    return [l.rstrip("\n").split("\t") for l in list(open(path))[1:]]


def main():
    traits, ssn_path, validate_path, spec = sys.argv[1:5]
    script_src = Path(sys.argv[5]).read_text() if len(sys.argv) > 5 else ""
    NE = wowdb2.open_table("TraitNodeEntry", directory=D)
    TD = wowdb2.open_table("TraitDefinition", directory=D)
    SN = wowdb2.open_table("SpellName", directory=D)
    SE = wowdb2.open_table("SpellEffect", directory=D)
    SS = wowdb2.open_table("SpecializationSpells", directory=D)
    CS = wowdb2.open_table("ChrSpecialization", directory=D)
    effs = defaultdict(list)
    for r in SE.by_id.values():
        if r["DifficultyID"] == 0:
            effs[r["SpellID"]].append(r)
    ssn = defaultdict(list)
    for sid, name in tsv(ssn_path):
        ssn[abs(int(sid))].append(name)
    bad = defaultdict(list)
    for l in open(validate_path):
        m = re.search(r"Spell `(\d+)` did not pass Validate\(\) function of script `(\w+)`", l)
        if m:
            bad[int(m.group(1))].append(m.group(2))
    entries = []
    for cfg, node, entry, rank in tsv(traits):
        ne = NE.by_id.get(int(entry))
        td = TD.by_id.get(ne["TraitDefinitionID"]) if ne else None
        if td and td["SpellID"] and int(rank) > 0:
            entries.append(("talent", td["SpellID"], int(rank)))
    for r in SS.by_id.values():
        if r["SpecID"] == int(spec):
            entries.append(("spec", r["SpellID"], 1))
    cs = CS.by_id.get(int(spec))
    if cs and cs["MasterySpellID1"]:
        entries.append(("mastery", cs["MasterySpellID1"], 1))
    seen = set()
    print(f"{'kind':7} {'spell':>8} {'rk':>2}  {'name':32} {'verdict':16} effects (index:effect/aura>trigger=points) | scripts | read-by")
    for kind, sid, rank in entries:
        if sid in seen:
            continue
        seen.add(sid)
        out, needs = [], []
        for e in sorted(effs.get(sid, []), key=lambda r: r["EffectIndex"]):
            ef, au, i = e["Effect"], e["EffectAura"], e["EffectIndex"]
            s = f"{i}:{ef}" + (f"/{au}" if au else "")
            if e["EffectTriggerSpell"]:
                s += f">{e['EffectTriggerSpell']}"
            if e["EffectBasePoints"]:
                s += f"={e['EffectBasePoints']:g}"
            out.append(s)
            if ef == 6 and au in SCRIPT_AURAS:
                needs.append(i)
            if ef in SCRIPT_EFFECTS:
                needs.append(i)
        scripts = ssn.get(sid, [])
        if sid in bad:
            verdict = "VALIDATE-FAIL"
        elif scripts:
            verdict = "script"
        elif needs:
            verdict = "DUMMY-NO-SCRIPT"
        else:
            verdict = "core"
        readby = "yes" if re.search(rf"\b{sid}\b", script_src) else ""
        n = SN.by_id.get(sid)
        print(f"{kind:7} {sid:>8} {rank:>2}  {(n['Name'] if n else '?')[:32]:32} {verdict:16} {' '.join(out)} | "
              f"{','.join(scripts)}{' failed ' + ','.join(bad[sid]) if sid in bad else ''} | {readby}")


if __name__ == "__main__":
    main()
