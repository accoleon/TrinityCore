# item 526 - Mole Machine to Shadowforge City (144181): spellclick 281586 + travel edge 2781

## Change
`sql/updates/world/master/2026_11_06_03_world_mole_machine_shadowforge.sql` (same shape as 2026_10_14_01):
144181 npcflag |= 16777216; npc_spellclick_spells (144181, 281586, 1, 0);
spell_target_position (281586, 0, 2081, 1703.5, 453.1, 201.7, 2.330, 40593).
Applied by the slice's updater: `updates` row `2026_11_06_03_world_mole_machine_shadowforge.sql RELEASED F73CD2178CC358F32F5D78C381667B88B9136FE8`.

z = 201.7: a bot placed at (1703.5, 453.1, 205) on map 2081 stood at z 201.5-201.6 within a second
(`.bots position`), creature 144132 at 12 yd stands at z 201.88; the scripted arrival below landed at z 201.68.

## Travel compile (slice world DB, never live)
`tools/travel-compiler/compile_travel.py --db "docker exec wow-slice-i526-db mysql -uroot -ptrinitycore world -N -e" --out stacks/active/slice-i526/scratch/travel-{pre,post}`

| | pre-migration | post-migration |
|---|---|---|
| emitted edges | 3641 | 3642 |
| kind 2 spellclick emitted | 2 | 3 |
| 2781 in dropped.tsv | line 468 `no gameobject/creature/areatrigger near source` | absent |
| edge 2779 | id 96, kind 2, 2081 -> 0, creature 143567, spell 288150 | identical row |

Row diff (ids stripped) pre vs post: 0 rows only in pre, 1 row only in post:
`(97,2,0,-8119.428,858.684,NULL,2081,1703.506,453.089,NULL,0,1,NULL,1,144181,281586,NULL,'Click the Mole Machine to Shadowforge City','data_transit.lua:2781',...)`
Loaded into the slice's characters DB; worldserver restarted.

## Bot proof (Dark Iron Dwarf warrior 'Moleback', staged)
`.bots create Moleback 34 1 0`, `.bots mode Moleback staged`; it logged in on 2081 and selected
'Dark Iron Dwarf Starter' (step 0 Moira 144152 / accept 51486); then `.bots place Moleback 0 -8115 862 76`.

This build logs the router hops as telemetry events (`Travel.executor.*` in bots-events.sqlite), not as Bots.log
text; the brief's `planner hop` / `executed:` / `done:` lines map to hop_open / hop_action / hop_done:

```
761 Travel.executor.hop_open   0    -8116.5 859.9 76.24  {"trip_no":1,"hop":2,"hops":3,"kind":"portal","edge_id":97,"title":"Click the Mole Machine to Shadowforge City","cost_s":10,"edge_kind":2}
762 Travel.executor.hop_action 0    -8116.5 859.9 76.24  {...,"edge_id":97,"summary":"spellclicked creature 144181 'Mole Machine to Shadowforge City' (spell 281586)"}
763 Travel.executor.hop_done   2081 1701.7 453.2 201.68 {...,"edge_id":97,"ms":254,"how":"map_changed"}
764 Travel.executor.hop_open   2081 1699.9 453.2 201.65 {"hop":3,"kind":"walk",...,"bot_z":201.654}
771 Travel.executor.hop_done   2081 1635.5 520.6 201.72 {"hop":3,"kind":"walk","ms":12827}
773 Guide.quest.accepted       2081 1635.5 520.6 201.72 {"step":1,"quest":51486,"from":"npc","entry":144152}
```
Bots.log: `Bot 'Moleback' MAP CHANGE 0 (-8116,860,76) -> 2081 (1704,453,202) options 0x10 spell 281586 alive true`.
Arrival z 201.68, then an 80 yd walk on the floor (z 201.47-201.72) to Moira and the accept; quest 51486 later
rewarded (character_queststatus_rewarded). DBErrors.log: 0 lines naming 144181 or 281586.

`acceptance.check`: `observe slice-i526 check --since-boot` -> 11 passed, 0 failed.
