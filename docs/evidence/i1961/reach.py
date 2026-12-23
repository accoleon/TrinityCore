"""Guide kill/mob rows whose objective meets the spell-click gates of DoKill (run from the repo root: reach.py <slice> <out.tsv>)."""
import subprocess, sys

slice_, out = sys.argv[1], sys.argv[2]


def q(sql, database="world"):
    text = subprocess.run(["tools/observe/observe", slice_, "db", "--database", database, sql],
                          check=True, capture_output=True, text=True).stdout.splitlines()
    return [line.split("\t") for line in text[1:]]


sys.path.insert(0, "dev-tools/wowdb2")
import wowdb2


spells = {}
table = wowdb2.open_table("SpellEffect")
for effect in (90, 134):
    for row in table.find(Effect=effect):
        misc = row["EffectMiscValue1"]
        misc = misc if isinstance(misc, int) else misc[0]
        spells.setdefault(int(row["SpellID"]), set()).add(int(misc))
for spell, misc in q("SELECT SpellID, EffectMiscValue1 FROM serverside_spell_effect WHERE Effect IN (90,134)"):
    spells.setdefault(int(spell), set()).add(int(misc))

HIDDEN = 0x8  # QUEST_OBJECTIVE_FLAG_HIDDEN
click = {}  # credit entry -> click creatures
for npc, spell in q("SELECT s.npc_entry, s.spell_id FROM npc_spellclick_spells s JOIN creature_template t ON t.entry=s.npc_entry "
                    "WHERE t.npcflag & 16777216"):
    for entry in spells.get(int(spell), ()):
        click.setdefault(entry, set()).add(int(npc))

ids = ",".join(map(str, sorted(click)))
killers = {}
for entry, k1, k2 in q(f"SELECT t.entry, t.KillCredit1, t.KillCredit2 FROM creature_template t WHERE (t.KillCredit1 IN ({ids}) "
                       f"OR t.KillCredit2 IN ({ids})) AND EXISTS (SELECT 1 FROM creature c WHERE c.id=t.entry)"):
    for credit in (int(k1), int(k2)):
        if credit in click and credit != int(entry):
            killers.setdefault(credit, set()).add(int(entry))

objectives = {}
for quest, kind, obj, flags in q("SELECT QuestID, Type, ObjectID, Flags FROM quest_objectives ORDER BY QuestID, `Order`"):
    if not int(flags) & HIDDEN:
        objectives.setdefault(int(quest), []).append((int(kind), int(obj)))

spawns = {}
for entry, mapid, x, y, faction, flags in q(f"SELECT c.id, c.map, c.position_x, c.position_y, t.faction, t.unit_flags FROM creature c "
                                             f"JOIN creature_template t ON t.entry=c.id WHERE c.id IN ({ids})"):
    spawns.setdefault(int(entry), []).append((int(mapid), float(x), float(y), int(faction), int(flags)))

death_credit = {int(r[0]) for r in q("SELECT action_param1 FROM smart_scripts WHERE action_type=33 AND source_type=0 AND event_type=6")}

rows = q("SELECT guide, step_order, action, quest_id, objective_index, world_x, world_y, map_id FROM bot_guide_step "
         "WHERE action IN ('kill','mob') AND quest_id>0 AND objective_index>0 ORDER BY guide, step_order, id", "characters")
lines = ["guide\tstep_order\taction\tquest\tobjective\tentry\tclick_creatures\tentry_spawns\tspawn_factions\tspawn_unit_flags\tsmartai_death_credit"]
seen = set()
for guide, order, action, quest, index, x, y, mapid in rows:
    objs = objectives.get(int(quest), [])
    if int(index) > len(objs):
        continue
    kind, entry = objs[int(index) - 1]
    if kind != 0 or entry not in click or killers.get(entry):
        continue
    own = spawns.get(entry, [])
    line = "\t".join([guide, order, action, quest, index, str(entry), ",".join(map(str, sorted(click[entry]))), str(len(own)),
                      ",".join(map(str, sorted({s[3] for s in own}))) or "-", ",".join(map(str, sorted({s[4] for s in own}))) or "-",
                      "yes" if entry in death_credit else "no"])
    if line not in seen:
        seen.add(line)
        lines.append(line)
open(out, "w").write("\n".join(lines) + "\n")
print(len(lines) - 1, "rows;", len({l.split("\t")[3] for l in lines[1:]}), "quests")
