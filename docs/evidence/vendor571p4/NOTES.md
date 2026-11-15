# item 571 p4 events (bots-events.sqlite, slice-i571, last run)

    sqlite3 logs/worldserver/bots-events.sqlite "select id,guid,feature,type,payload from event where subsystem='Items' and payload like '%\"how\":\"mount\"%' order by id"

    1962|12|vendor|mount_granted|{"how":"mount","spell":122708,"in_collection":true}
    1963|12|vendor|visit|{"phase":"critical","how":"mount","durability_pct":0,"free_slots":150,"repair_copper":485,"sellable":11,"bags":4}
    1964|12|vendor|visit|{"phase":"refused","how":"mount","why":"cast_refused","result":114,"outdoors":false,"silenced":false}
    2615|10|vendor|visit|{"phase":"refused","how":"mount","why":"yak_not_known"}
    4024|10|vendor|visit|{"phase":"refused","how":"mount","why":"yak_not_known"}
    4042|12|vendor|visit|{"phase":"refused","how":"mount","why":"yak_not_known"}
    5284|10|vendor|mount_granted|{"how":"mount","spell":122708,"was_listed":true,"known":true}
    5285|10|vendor|visit|{"phase":"critical","how":"mount","durability_pct":0,"free_slots":146,"repair_copper":505,"sellable":11,"bags":4}
    5286|10|vendor|visit|{"phase":"refused","how":"mount","why":"cast_refused","result":114,"outdoors":false,"silenced":false}
    5301|12|vendor|mount_granted|{"how":"mount","spell":122708,"was_listed":true,"known":true}
    5302|12|vendor|visit|{"phase":"critical","how":"mount","durability_pct":0,"free_slots":150,"repair_copper":485,"sellable":11,"bags":4}
    5303|12|vendor|visit|{"phase":"refused","how":"mount","why":"cast_refused","result":114,"outdoors":false,"silenced":false}
    7361|47|vendor|visit|{"phase":"critical","how":"mount","durability_pct":97,"free_slots":0,"repair_copper":1,"sellable":14,"bags":0}
    7377|47|vendor|visit|{"phase":"seated","how":"mount","vendor":62822,"ms":1759}
    7378|47|repair|repaired|{"how":"mount","copper":1,"broken":false,"left_copper":0,"vendor":62822}
    7379|47|sell|sold|{"how":"mount","why":"mount","n":14,"copper":55,"items":[[2362,1,3],[1411,1,4],[1411,1,4],[1411,1,4],[1411,1,4],[1411,1,4],[1411,1,4],[1411,1,4],[1411,1,4],[1411,1,4],[1411,1,4],[1411,1,4],[1411,1,4],[1411,1,4]]}
    7380|47|vendor|visit|{"phase":"done","how":"mount","vendor":62822,"spawn":0,"name":"Cousin Slowhands","repaired_copper":1,"sold":14,"sold_copper":55,"left":0}
    7381|47|bags|bought|{"how":"mount","item":60335,"price":120000,"money_before":200054,"money_after":80054,"slot":30,"bags":1,"free_slots":28}
    7382|47|vendor|visit|{"phase":"done","how":"mount","why":"done","vendor":62822}
    8153|47|vendor|visit|{"phase":"critical","how":"mount","durability_pct":10,"free_slots":26,"repair_copper":360,"sellable":2,"bags":1}
    8173|47|vendor|visit|{"phase":"seated","how":"mount","vendor":62822,"ms":1758}
    8174|47|repair|repaired|{"how":"mount","copper":360,"broken":false,"left_copper":0,"vendor":62822}
    8175|47|sell|sold|{"how":"mount","why":"mount","n":2,"copper":8,"items":[[1411,1,4],[1411,1,4]]}
    8176|47|vendor|visit|{"phase":"done","how":"mount","vendor":62822,"spawn":0,"name":"Cousin Slowhands","repaired_copper":360,"sold":2,"sold_copper":8,"left":0}
    8177|47|bags|bought|{"how":"mount","item":60335,"price":120000,"money_before":129702,"money_after":9702,"slot":31,"bags":2,"free_slots":42}
    8178|47|vendor|visit|{"phase":"done","how":"mount","why":"done","vendor":62822}

Riding: Yakride (guid 48) created level 1: 130092 known at login, 33388 unknown; after 'character level Yakride 10': HasSpell(33388)=1, HasSpell(130092)=1, Travel executor mount events 6961/7119 (spell 130092). No LearnSpell by the framework.
Skyriding Basics 376777: not removed. TrinityCore teaches it only through adv_flying_check (spell_advanced_flying.cpp:769), which returns early for a bot session (:754-759); SpellLevels BaseLevel 10 has no SkillLineAbility, so no skill-reward path teaches it.
Not exercised: unreachable abandon (no bot at Aldrassil), Westfall clone bots are indoors (area 5289, cast refused result 114 ONLY_OUTDOORS, logged and backed off 10 min).
