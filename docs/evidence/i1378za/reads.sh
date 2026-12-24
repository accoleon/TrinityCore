#!/bin/sh
# The database reads gen.py takes, from the slice before the creature file is applied: reads.sh <work dir> <slice>
set -e
cd "$1"; S=$2; O=/home/accoleon/wowmidnight/tools/observe/observe
db() { $O "$S" db --database world "$1"; }
ids=$(python3 -I -c "import json;print(','.join(str(n['id']) for n in json.load(open('npcs.json')) if n['id']>=235000))")
box="c.map=0 AND c.position_x BETWEEN 2200 AND 8400 AND c.position_y BETWEEN -12700 AND -3600"
db "SELECT c.guid,c.id,c.position_x,c.position_y,c.position_z,t.name,t.faction,t.npcflag,IFNULL(d.ContentTuningID,0),t.AIName,IFNULL(d.LootID,0),(SELECT COUNT(*) FROM smart_scripts s WHERE s.source_type=0 AND s.entryorguid=c.id AND s.action_type=11),c.spawntimesecs,c.PhaseId,c.PhaseGroup,c.MovementType,c.wander_distance FROM creature c JOIN creature_template t ON t.entry=c.id LEFT JOIN creature_template_difficulty d ON d.Entry=c.id AND d.DifficultyID=0 WHERE $box AND c.guid NOT BETWEEN 99970001 AND 99979999" > existing.tsv
db "SELECT t.entry,t.faction,t.npcflag,t.AIName,t.ScriptName,t.Classification,IFNULL(d.ContentTuningID,-1),IFNULL(d.LootID,0),IFNULL(d.SkinLootID,0),IFNULL(d.GoldMax,0),(SELECT COUNT(*) FROM smart_scripts s WHERE s.source_type=0 AND s.entryorguid=t.entry),(SELECT COUNT(*) FROM creature_loot_template l WHERE l.Entry=d.LootID AND l.QuestRequired=0),(SELECT COUNT(*) FROM creature_template_addon a WHERE a.entry=t.entry),(SELECT COUNT(*) FROM creature_template_model m WHERE m.CreatureID=t.entry),(SELECT COUNT(*) FROM creature_queststarter q WHERE q.id=t.entry)+(SELECT COUNT(*) FROM creature_questender q WHERE q.id=t.entry)+(SELECT COUNT(*) FROM gossip_menu_option o JOIN creature_template_gossip g ON g.MenuID=o.MenuID WHERE g.CreatureID=t.entry)+(SELECT COUNT(*) FROM npc_spellclick_spells n WHERE n.npc_entry=t.entry) FROM creature_template t LEFT JOIN creature_template_difficulty d ON d.Entry=t.entry AND d.DifficultyID=0 WHERE t.entry IN ($ids)" > state.tsv
db "SELECT l.Entry,l.Item FROM creature_loot_template l WHERE l.Entry IN ($ids)" > existing-loot.tsv
db "SELECT c.position_x,c.position_y,c.position_z,t.npcflag,t.name,c.id FROM creature c JOIN creature_template t ON t.entry=c.id WHERE $box AND (t.npcflag & (2|65536|8192) <> 0 OR c.id=236518)" > hubs.tsv
db "SELECT position_x,position_y,position_z,0,'quest object',id FROM gameobject WHERE id IN (506541,506539,506504,548746)" | tail -n +2 >> hubs.tsv
db "SELECT position_x,position_y FROM creature c JOIN creature_template t ON t.entry=c.id WHERE c.map=0 AND t.faction IN (14,16) AND c.guid NOT BETWEEN 99970001 AND 99979999" > enemies-before.tsv
db "SELECT DISTINCT CrystalX,CrystalY,CrystalZ FROM prey_hunt_target WHERE Zone=2" > points.tsv
db "SELECT p.QuestObjectID,AVG(pt.X),AVG(pt.Y) FROM quest_poi p JOIN quest_poi_points pt ON pt.QuestID=p.QuestID AND pt.Idx1=p.Idx1 WHERE p.MapID=0 AND p.QuestObjectID IN ($ids) GROUP BY p.QuestObjectID,p.QuestID,p.Idx1" > poi.tsv
