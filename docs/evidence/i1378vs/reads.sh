#!/bin/sh
# The world data reads of gen.py and check, taken before the creature file is applied: reads.sh <work dir> <slice>
q() { /home/accoleon/wowmidnight/tools/observe/observe "$SL" db --database world "$1"; }
S=$1; SL=$2
IDS=$(python3 -c "import json;print(','.join(str(n['id']) for n in json.load(open('$S/npcs.json'))))")
q "SELECT c.guid,c.id,c.position_x,c.position_y,c.position_z,t.name,t.faction,t.npcflag,IFNULL(d.ContentTuningID,0),t.AIName,IFNULL(d.LootID,0),c.wander_distance FROM creature c JOIN creature_template t ON t.entry=c.id LEFT JOIN creature_template_difficulty d ON d.Entry=c.id AND d.DifficultyID=0 WHERE c.map=2771" > $S/existing.tsv
q "SELECT t.entry,t.faction,t.npcflag,t.AIName,t.ScriptName,t.Classification,IFNULL(d.ContentTuningID,-1),IFNULL(d.LootID,0),IFNULL(d.SkinLootID,0),IFNULL(d.GoldMax,0),(SELECT COUNT(*) FROM smart_scripts s WHERE s.source_type=0 AND s.entryorguid=t.entry),(SELECT COUNT(*) FROM creature_loot_template l WHERE l.Entry=d.LootID AND l.QuestRequired=0),(SELECT COUNT(*) FROM creature_template_addon a WHERE a.entry=t.entry),(SELECT COUNT(*) FROM creature_template_model m WHERE m.CreatureID=t.entry),(SELECT COUNT(*) FROM creature_queststarter q WHERE q.id=t.entry)+(SELECT COUNT(*) FROM creature_questender q WHERE q.id=t.entry)+(SELECT COUNT(*) FROM gossip_menu_option o JOIN creature_template_gossip g ON g.MenuID=o.MenuID WHERE g.CreatureID=t.entry) FROM creature_template t LEFT JOIN creature_template_difficulty d ON d.Entry=t.entry AND d.DifficultyID=0 WHERE t.entry IN ($IDS)" > $S/state.tsv
q "SELECT Entry,Item FROM creature_loot_template WHERE Entry IN ($IDS)" > $S/existing-loot.tsv
q "SELECT c.position_x,c.position_y,c.position_z,t.npcflag,t.name,t.entry FROM creature c JOIN creature_template t ON t.entry=c.id WHERE c.map=2771 AND t.npcflag & (2|8192|65536)" > $S/hubs.tsv
q "SELECT CrystalX,CrystalY,CrystalZ FROM prey_hunt_target WHERE Zone=4 GROUP BY 1,2,3" > $S/points.tsv
