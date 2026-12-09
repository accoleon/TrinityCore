#!/usr/bin/env python3
"""For each bot: its primary spec, the bot-owned config of that spec, ranks bought, and HasSpell of two
bought talents (the two highest-node-id spell talents) through `bots knows`. Usage: talent_sample.py SLICE NAME..."""
import json, subprocess, sys
ROOT = "/home/accoleon/wowmidnight"
slice_, names = sys.argv[1], sys.argv[2:]
def db(sql):
    out = subprocess.run([f"{ROOT}/tools/observe/observe", slice_, "db", sql], capture_output=True, text=True).stdout
    lines = [l.split("\t") for l in out.strip().splitlines()]
    return lines[1:] if lines else []
def wow(table, i):
    out = subprocess.run([f"{ROOT}/dev-tools/wowdb2/bin/wowdb2", "get", table, "--id", str(i)], capture_output=True, text=True).stdout
    d = {}
    for l in out.splitlines():
        p = l.split(None, 1)
        if len(p) == 2: d[p[0]] = p[1]
    return d
def knows(name, spell):
    out = subprocess.run([f"{ROOT}/tools/observe/observe", slice_, "console", f"bots knows {name} {spell}"], capture_output=True, text=True).stdout
    return out.strip().splitlines()[-1] if out.strip() else "?"
for n in names:
    r = db(f"SELECT c.guid, c.primarySpecialization FROM characters c WHERE c.name='{n}'")
    if not r: print(n, "missing"); continue
    guid, spec = r[0]
    cfg = db(f"SELECT traitConfigId FROM character_trait_config WHERE guid={guid} AND type=1 AND chrSpecializationId={spec}")
    cid = cfg[0][0] if cfg else None
    ents = db(f"SELECT traitNodeId, traitNodeEntryId, `rank` FROM character_trait_entry WHERE guid={guid} AND traitConfigId={cid} AND `rank`>0 ORDER BY traitNodeId DESC") if cid else []
    ranks = sum(int(e[2]) for e in ents)
    picks = []
    for node, entry, rank in ents:
        d = wow("TraitNodeEntry", entry); td = d.get("TraitDefinitionID")
        sp = wow("TraitDefinition", td).get("SpellID") if td else None
        sub = wow("TraitNode", node).get("TraitSubTreeID", "0")
        if sp and sp != "0" and sub == "0":
            picks.append((sp, wow("SpellName", sp).get("Name", "?")))
        if len(picks) == 2: break
    print(f"{n}: spec {spec}, config {cid}, bought ranks {ranks}")
    for sp, nm in picks:
        print(f"  {nm} ({sp}): {knows(n, sp)}")
