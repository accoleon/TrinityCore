#!/usr/bin/env python3
"""Item-effect audit of a stage file's bots: every spell their gear carries (ItemEffect / ItemXItemEffect, bonus
ITEM_EFFECT_ID, SpellItemEnchantment equip/combat/use spells of enchants and gems, ItemSetSpell bonuses with the
piece count and spec) with talent-audit's per-effect verdict, the proc chance, RPPM and its modifiers.

usage: item-audit.py <stage file> <slice tree> [--json out.json]
"""
import json
import re
import sys
from collections import defaultdict
from importlib.machinery import SourceFileLoader
from pathlib import Path

MAIN = Path("/home/accoleon/wowmidnight")
import importlib.util  # noqa: E402
_loader = SourceFileLoader("talent_audit", str(MAIN / "tools/talent-audit/talent-audit"))
_spec = importlib.util.spec_from_loader("talent_audit", _loader)
ta = importlib.util.module_from_spec(_spec)
sys.modules["talent_audit"] = ta
_loader.exec_module(ta)
sys.path.insert(0, str(MAIN / "dev-tools" / "wowdb2"))
import wowdb2  # noqa: E402

DBC = MAIN / "data/dbc/enUS"
TRIG = {0: "use", 1: "equip", 2: "chance-on-hit", 5: "learn", 6: "pickup"}
ENCH = {1: "combat", 3: "equip", 7: "use"}
PPM_MOD = {1: "haste", 2: "crit", 3: "class", 4: "spec", 5: "race", 6: "item level", 7: "battleground"}
SPEC = {"Brewmaster": 268, "Restoration": 264, "Feral": 103, "Arms": 71, "Outlaw": 260}


def T(name):
    return wowdb2.open_table(name, directory=str(DBC))


def stage_gear(text):
    bots, cur = [], None
    for line in text.splitlines():
        m = re.match(r"bot (\S+) \S+ \S+ (\S+) (\S+)", line)
        if m:
            cur = dict(name=m[1], cls=m[2], spec=m[3], gear=[])
            bots.append(cur)
            continue
        m = re.match(r"\s+(\w+)=,id=(\d+)(.*)", line)
        if m and cur is not None:
            rest = m[3].split("#")[0]
            kv = dict(re.findall(r"(\w+)=([\d/]+)", rest))
            cur["gear"].append(dict(slot=m[1], id=int(m[2]),
                                    bonus=[int(x) for x in kv.get("bonus_id", "").split("/") if x],
                                    enchant=int(kv.get("enchant_id", 0) or 0),
                                    gems=[int(x) for x in kv.get("gem_id", "").split("/") if x]))
    return bots


def main():
    stage, tree = Path(sys.argv[1]), Path(sys.argv[2])
    out_json = sys.argv[sys.argv.index("--json") + 1] if "--json" in sys.argv else None
    world = sorted((MAIN / "tdb").glob("TDB_full_world_*.sql"))[-1:]
    for d in (tree / "sql/updates/world", MAIN / "local_sql_fixes/world"):
        world += sorted(Path(d).rglob("*.sql"), key=lambda p: p.name)
    code = ta.load_code(tree, world)
    data = ta.Db2Data(DBC)
    item_fx = {r.id: r for r in T("ItemEffect").records}
    x_fx = defaultdict(list)
    for r in T("ItemXItemEffect").records:
        x_fx[r.parent_id].append(r.get("ItemEffectID"))
    bonus = defaultdict(list)
    for r in T("ItemBonus").records:
        bonus[r.parent_id].append(r)
    sparse = T("ItemSparse").by_id
    ench = T("SpellItemEnchantment").by_id
    gemprop = T("GemProperties").by_id
    setspell = defaultdict(list)
    for r in T("ItemSetSpell").records:
        setspell[r.parent_id].append(r)
    auraopt = {}
    for r in T("SpellAuraOptions").records:
        if r.get("DifficultyID") == 0:
            auraopt[r.parent_id] = r
    ppm = T("SpellProcsPerMinute").by_id
    ppm_mod = defaultdict(list)
    for r in T("SpellProcsPerMinuteMod").records:
        ppm_mod[r.parent_id].append(r)

    def proc_info(sid):
        o = auraopt.get(sid)
        if not o:
            return ""
        s = []
        if o.get("ProcChance") and o.get("ProcChance") not in (0, 101):
            s.append("chance %d%%" % o.get("ProcChance"))
        pid = o.get("SpellProcsPerMinuteID")
        if pid and pid in ppm:
            p = ppm[pid]
            mods = ", ".join("%s(%d) x%.3g" % (PPM_MOD.get(m.get("Type"), m.get("Type")), m.get("Param"), m.get("Coeff"))
                             for m in ppm_mod.get(pid, []))
            s.append("RPPM %.3g flags %d%s" % (p.get("BaseProcRate"), p.get("Flags"), (" [" + mods + "]") if mods else ""))
        if o.get("ProcCategoryRecovery"):
            s.append("icd %d ms" % o.get("ProcCategoryRecovery"))
        if sid in code.spell_procs:
            s.append("spell_proc row")
        return "; ".join(s)

    bots = stage_gear(stage.read_text())
    out = []
    for b in bots:
        spells = []  # (source, kind, spell id)
        set_count = defaultdict(int)
        for g in b["gear"]:
            name = sparse[g["id"]].get("Display") if g["id"] in sparse else "?"
            src = "%s %d %s" % (g["slot"], g["id"], name)
            for eid in x_fx.get(g["id"], []):
                e = item_fx.get(eid)
                if e and e.get("SpellID"):
                    spells.append((src, "item " + TRIG.get(e.get("TriggerType"), str(e.get("TriggerType"))), e.get("SpellID"), e.get("ChrSpecializationID")))
            for bl in g["bonus"]:
                for r in bonus.get(bl, []):
                    if r.get("Type") == 23:
                        e = item_fx.get(r.get("Value1"))
                        if e and e.get("SpellID"):
                            spells.append((src + " bonus %d" % bl, "bonus " + TRIG.get(e.get("TriggerType"), "?"), e.get("SpellID"), e.get("ChrSpecializationID")))
            encs = [("enchant %d" % g["enchant"], g["enchant"])] if g["enchant"] else []
            for gm in g["gems"]:
                gp = sparse[gm].get("GemProperties") if gm in sparse else 0
                if gp and gp in gemprop:
                    encs.append(("gem %d %s" % (gm, sparse[gm].get("Display")), gemprop[gp].get("EnchantId")))
            for label, eid in encs:
                e = ench.get(eid)
                if not e:
                    continue
                for i in (1, 2, 3):
                    t = e.get("Effect%d" % i)
                    if t in ENCH and e.get("EffectArg%d" % i):
                        spells.append((src + " " + label + " (" + re.sub(r"\s*\|A.*", "", e.get("Name") or "") + ")", "enchant " + ENCH[t], e.get("EffectArg%d" % i), 0))
            iset = sparse[g["id"]].get("ItemSet") if g["id"] in sparse else 0
            if iset:
                set_count[iset] += 1
        for iset, n in set_count.items():
            for r in setspell.get(iset, []):
                if r.get("ChrSpecID") and r.get("ChrSpecID") != SPEC.get(b["spec"]):
                    continue
                kind = "set %d/%d" % (r.get("Threshold"), n) + ("" if n >= r.get("Threshold") else " INACTIVE")
                spells.append(("item set %d" % iset, kind, r.get("SpellID"), r.get("ChrSpecID")))
        known = {s[2] for s in spells}
        auditor = ta.Auditor(data, code, known)
        rows = []
        for src, kind, sid, spec in spells:
            if spec and spec != SPEC.get(b["spec"]):
                continue
            r = auditor.judge_spell(sid)
            trig = []
            for e in data.spell(sid).effects:
                if e.trigger and data.exists(e.trigger):
                    tr = auditor.judge_spell(e.trigger, 1)
                    trig.append(dict(id=e.trigger, name=tr.name, verdict=tr.verdict, reason=tr.reason, proc=proc_info(e.trigger),
                                     effects=[x.summary for x in tr.effects]))
            rows.append(dict(source=src, kind=kind, id=sid, name=r.name, verdict=r.verdict, reason=r.reason, proc=proc_info(sid),
                             effects=[x.summary + " -> " + x.verdict for x in r.effects], triggers=trig))
        out.append(dict(bot=b["name"], spec=b["spec"], rows=rows))
    for b in out:
        print("## %s (%s)\n" % (b["bot"], b["spec"]))
        print("| source | kind | spell | verdict | proc | effects / reason |\n|---|---|---|---|---|---|")
        for r in b["rows"]:
            eff = "; ".join(r["effects"]) + " || " + r["reason"]
            for t in r["triggers"]:
                eff += " || trig %d %s: %s (%s) %s" % (t["id"], t["name"], t["verdict"], "; ".join(t["effects"]), t["proc"])
            print("| %s | %s | %d %s | %s | %s | %s |" % (r["source"], r["kind"], r["id"], r["name"], r["verdict"], r["proc"], eff.replace("|", "/")))
        print()
    if out_json:
        Path(out_json).write_text(json.dumps(out, indent=1))


main()
