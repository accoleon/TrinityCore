# Talk row hands the cursor to the step's turn-in

Guide: Eversong Woods (Full Zone), Zygor steps 106, 117, 118. Stage file: `i1947.stage` (bots Recoa, Recob, Recoc =
guid 95, 96, 97; built from `bots` 14e07bc0f6b plus this change). One wave.

| bot | step | handover | turned in (entry) | 91284 objective | next Zygor step opened | step failed / quest given up |
|---|---|---|---|---|---|---|
| Recoa | 106 | 1741 (171 to 172) | 1774: 91291 (245200) | 1776: 246167 0 to 1 | 1778: 107 | none |
| Recob | 117 | 1735 (194 to 195) | 1746: 91288 (245202) | 1754: 246166 0 to 1 | 1756: 118 | none |
| Recoc | 118 | 1738 (197 to 198) | 1749: 91292 (245201) | 1764: 246168 0 to 1 | 1766: 119 | none |

The three item objectives are quest-bound (`quest_objectives.Flags2 = 1`): the item is a counter on the objective and
is not stored in the inventory. After `saveall`, `character_queststatus_objectives` holds 1 for each bot's objective and
`character_queststatus_rewarded` holds its test quest. The spec's `quest held` line staged 91284 with no counts.

After the checked window: Recob holds at the talk row of step 118 (row 1877) and Recoc, rewound from step 119 to 117
for its missing objectives (row 1952), holds at that talk row (row 2031). Neither holds the step's test quest, so the
hold is unchanged there.

Migration: `updates` row `2026_12_22_94_world_spell_loot_recommendations.sql`, RELEASED, applied by the boot
(Server.log: `Applying update`). DBErrors.log has no line naming 133787-133789.

## Event rows (bots-events.sqlite, `guide` payload key removed)

```
1735|96|Guide.step.bound|{"step":195,"kind":"turnin_source_handover","from_step":194,"to_step":195,"quest":91288,"objective_quest":91284,"objective":1}
1738|97|Guide.step.bound|{"step":198,"kind":"turnin_source_handover","from_step":197,"to_step":198,"quest":91292,"objective_quest":91284,"objective":3}
1741|95|Guide.step.bound|{"step":172,"kind":"turnin_source_handover","from_step":171,"to_step":172,"quest":91291,"objective_quest":91284,"objective":2}
1746|96|Guide.quest.turned_in|{"step":195,"quest":91288,"quest_level":81,"to":"npc","entry":245202,"xp":11900,"reward_item":0}
1749|97|Guide.quest.turned_in|{"step":198,"quest":91292,"quest_level":81,"to":"npc","entry":245201,"xp":5950,"reward_item":0}
1754|96|Guide.quest.objective|{"step":196,"quest":91284,"objective":462412,"objective_type":1,"object":246166,"from":0,"to":1,"required":1}
1756|96|Guide.step.open|{"step":197,"zygor_step":118,"action":"talk","quest_id":91284,"objective":3,"npc_id":245201,"npc_name":"Magister Jaronis","gameobject_id":0,"item_id":0,"from_step":195,"step_map":0,"step_x":9242.494140625,"step_y":-3924.2900390625}
1764|97|Guide.quest.objective|{"step":199,"quest":91284,"objective":462414,"objective_type":1,"object":246168,"from":0,"to":1,"required":1}
1766|97|Guide.step.open|{"step":200,"zygor_step":119,"action":"talk","quest_id":0,"objective":-1,"npc_id":246557,"npc_name":"Kyltus Bloodburn","gameobject_id":0,"item_id":0,"from_step":198,"step_map":0,"step_x":9248.771484375,"step_y":-3866.861083984375}
1774|95|Guide.quest.turned_in|{"step":172,"quest":91291,"quest_level":81,"to":"npc","entry":245200,"xp":14900,"reward_item":0}
1776|95|Guide.quest.objective|{"step":173,"quest":91284,"objective":462413,"objective_type":1,"object":246167,"from":0,"to":1,"required":1}
1778|95|Guide.step.open|{"step":174,"zygor_step":107,"action":"talk","quest_id":0,"objective":-1,"npc_id":245202,"npc_name":"Ranger Hannovia","gameobject_id":0,"item_id":0,"from_step":172,"step_map":0,"step_x":9331.6279296875,"step_y":-3827.320068359375}
1877|96|Guide.step.bound|{"step":197,"kind":"talk_target_unusable","quest":91284,"entry":245201,"spawn":99482632,"why":"no_gossip_flag","yd":1.061567783355713,"budget_ms":450000,"held_ms":0}
1952|97|Guide.cursor.rewound|{"step":194,"result":"retry","reason":"objectives","quest":91284,"to_step":194,"action":"talk","attempt":1}
2031|97|Guide.step.bound|{"step":194,"kind":"talk_target_unusable","quest":91284,"entry":245202,"spawn":99482633,"why":"no_gossip_flag","yd":0.3187577724456787,"budget_ms":450000,"held_ms":0}
```
