    # Kalvin (guid 94) vendor-yak events, slice i1837 bots-events.sqlite
    
    ## Before the rotation gate (quest-tick gate only, rev 070481747b+)
    4951|2026-12-15 04:45:45|Items vendor visit|{"phase":"critical","how":"mount","durability_pct":0,"free_slots":49,"repair_copper":435362,"sellable":1,"bags":4}
    4952|2026-12-15 04:45:47|Travel executor dismount|{"spell":122708,"in_air":false,"site":"BotRotationMgrTick.cpp:5242"}
    4953|2026-12-15 04:45:54|Combat rotation cast_verified|{"spell":6673,"target_entry":0,"target":"Kalvin","hp_from":11088,"hp_to":11088,"aura":true,"heal_landed":false,"site":"BotRotationMgrTick.cpp:5597","cast_distance":0,"read_distance":0,"deferrals":0,"deferred_by":"","read_ms":303,"power_before":0,"runes_before":-1}
    4954|2026-12-15 04:45:55|Items vendor visit|{"phase":"abandoned","how":"mount","why":"not_mounted","still_critical":false,"vendor":0}
    5426|2026-12-15 04:48:00|Items vendor visit|{"phase":"critical","how":"mount","durability_pct":0,"free_slots":49,"repair_copper":435362,"sellable":1,"bags":4}
    5427|2026-12-15 04:48:02|Travel executor dismount|{"spell":122708,"in_air":false,"site":"BotRotationMgrTick.cpp:5242"}
    5429|2026-12-15 04:48:10|Items vendor visit|{"phase":"abandoned","how":"mount","why":"not_mounted","still_critical":false,"vendor":0}
    
    ## After the rotation gate
    6536|2026-12-15 04:50:57|Pool login attached|{}
    6546|2026-12-15 04:50:57|Items vendor visit|{"phase":"critical","how":"mount","durability_pct":0,"free_slots":49,"repair_copper":435362,"sellable":1,"bags":4}
    6547|2026-12-15 04:50:59|Items vendor visit|{"phase":"seated","how":"mount","vendor":62822,"ms":1499}
    6548|2026-12-15 04:50:59|Items repair repaired|{"how":"mount","copper":435362,"broken":true,"left_copper":0,"vendor":62822}
    6549|2026-12-15 04:50:59|Items sell sold|{"how":"mount","why":"mount","n":1,"copper":6374,"items":[[192617,1,6374]]}
    6550|2026-12-15 04:50:59|Items vendor visit|{"phase":"done","how":"mount","vendor":62822,"spawn":0,"name":"Cousin Slowhands","repaired_copper":435362,"sold":1,"sold_copper":6374,"left":0}
    6551|2026-12-15 04:50:59|Items vendor visit|{"phase":"dismounted","how":"mount","why":"done","still_critical":false,"vendor":62822}
    6608|2026-12-15 04:51:05|cast_verified|{"spell":23881,"target_entry":186362,"target":"Brackenhide Rotflinger","hp_from":9607,"hp_to":8210,"aura":false,"heal_landed":false,"site":"BotRotationMgrTick.cpp:5598","cast_distance":0,"read_distance":0,"deferrals":0,"deferred_by":"","read_ms":301,"power_before":564,"runes_before":-1}
    6615|2026-12-15 04:51:07|cast_verified|{"spell":85288,"target_entry":186362,"target":"Brackenhide Rotflinger","hp_from":8210,"hp_to":7017,"aura":false,"heal_landed":false,"site":"BotRotationMgrTick.cpp:5598","cast_distance":0,"read_distance":0,"deferrals":0,"deferred_by":"","read_ms":302,"power_before":644,"runes_before":-1}
    6642|2026-12-15 04:51:09|cast_verified|{"spell":184367,"target_entry":186362,"target":"Brackenhide Rotflinger","hp_from":6172,"hp_to":4964,"aura":false,"heal_landed":false,"site":"BotRotationMgrTick.cpp:5598","cast_distance":0,"read_distance":0,"deferrals":0,"deferred_by":"","read_ms":300,"power_before":878,"runes_before":-1}
    
    SPELL_FAILED_EQUIPPED_ITEM_CLASS refusals after 6551: 0; in the same run before 6546: 65
