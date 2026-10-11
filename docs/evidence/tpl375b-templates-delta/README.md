# Item 375 round 2 acceptance (slice tpl375b)

Migrations (sql/updates/world/master/):
- 2026_10_10_02_world_creature_templates_for_template_less_mine_spawns.sql (34987 B): 83 creature_template, 0 smart_scripts INSERT, 0 AIName SmartAI UPDATE (grep counts 0/0; "smart" appears only in header comments).
- 2026_10_10_03_world_delta_spawn_pack_template_less_mine_spawns.sql (36962 B): 217 spawns + 1 addon, block 99274420..99274636.

Recipe: tdb-port --live wow-tpl375b-db entries emit --maps 1642,1643,1220,1116,2222,870,2444,2601 --template-spawns mine --skip-smart-scripts ...;
then emit --only-entries-from-template-sql <file 02> (planned before applying). wow-sql-migration check: verdict ok.

Result: baseline (boot0, before migrations) DBErrors 3823; boot1 3823 (byte-identical); boot2 3823 (identical).
Boot1 applied 02 and 03 once each ("Applying update" lines, updates rows count 1 each); boot2 applied nothing.
DB: 83/83 templates, 217 block spawns. Loaded 537616 creatures (baseline) -> 537833 (+217).
Whole-word matches of the 83 entries in DBErrors: 0 (baseline and boot1). Block guids: 0.
Round-1 residuals gone: npc_spellclick 900300, skinning 900210, pickpocketing 900104/900105 (aggregate line absent in baseline and boot1).
Per-type diff vs baseline: none.
