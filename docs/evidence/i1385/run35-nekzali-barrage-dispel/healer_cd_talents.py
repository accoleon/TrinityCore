#!/usr/bin/env python3
"""Share of retail raid finder healers of The Venomous Abyss (run 14's talent census, raw/players.tsv) whose talents
take each raid cooldown, at Nek'zali (DungeonEncounter 3470) and over the whole zone, and whether the bots' default
build (`<spec>-default`, run 14's builds.tsv) takes it.
  healer_cd_talents.py <run14 dir>
"""
import importlib.machinery
import importlib.util
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path("/home/accoleon/wowmidnight")
loader = importlib.machinery.SourceFileLoader("stage_library", str(ROOT / "tools/stage-library/stage-library"))
s = importlib.util.spec_from_loader("stage_library", loader)
sl = importlib.util.module_from_spec(s)
sys.modules["stage_library"] = sl
loader.exec_module(sl)

t = sl.Talents(sl.DB2_DIR)
table = sl.open_db2(sl.DB2_DIR)
entry_def = {r.id: r.get("TraitDefinitionID") for r in table("TraitNodeEntry").records}
defs = {r.id: r.get("SpellID") for r in table("TraitDefinition").records}
CDS = {256: {62618: 'Power Word: Barrier', 421453: 'Ultimate Penitence', 472433: 'Evangelism', 47536: 'Rapture'},
       257: {64843: 'Divine Hymn', 200183: 'Apotheosis'},
       264: {108280: 'Healing Tide Totem', 98008: 'Spirit Link Totem', 114052: 'Ascendance'},
       1468: {359816: 'Dream Flight', 363534: 'Rewind', 370984: 'Emerald Communion'},
       270: {115310: 'Revival', 388615: 'Restoral', 325197: 'Invoke Chi-Ji', 322118: "Invoke Yu'lon", 443028: 'Celestial Conduit'},
       65: {31821: 'Aura Mastery'},
       105: {740: 'Tranquility', 33891: 'Incarnation: Tree of Life', 197721: 'Flourish'}}


def spells(spec, text):
    d = t.decode(text, spec)
    return {defs.get(entry_def.get(entry)) for node, (entry, rank) in d["nodes"].items()}


run14 = Path(sys.argv[1])
rows = [l.rstrip('\n').split('\t') for l in open(run14 / 'raw/players.tsv')][1:]
default = {}
for l in open(run14 / 'builds.tsv'):
    f = l.rstrip('\n').split('\t')
    if f and f[0].isdigit():
        default[int(f[0])] = next((x for x in f if x.startswith('C') and len(x) > 60), None)
for spec, cds in CDS.items():
    zone, nek = defaultdict(int), defaultdict(int)
    nz = nn = 0
    for r in rows:
        if int(r[0]) != spec:
            continue
        try:
            have = spells(spec, r[5])
        except Exception:
            continue
        nz += 1
        is_nek = r[3] == '3470'
        nn += is_nek
        for sp in cds:
            if sp in have:
                zone[sp] += 1
                nek[sp] += is_nek
    dflt = spells(spec, default[spec]) if default.get(spec) else set()
    for sp, name in cds.items():
        print(f'{spec}\t{name} ({sp})\tNek\'zali {nek[sp]}/{nn}\tzone {zone[sp]}/{nz}\tdefault build {"yes" if sp in dflt else "no"}')
