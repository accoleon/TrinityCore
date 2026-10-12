# item 439 round 2 - remapped LoreWalker large entries, remapped-only content (slice remap439b)

Migrations: 2026_10_12_02_world_creature_templates_remapped_large_entries.sql (35 templates + remapped-only content),
2026_10_12_03_world_delta_spawn_pack_remapped_large_entries.sql (431 spawns + 9 addons, guid block 99274637..99275067;
375's block 99274420..99274636 not overlapped).
Flags (all with --live wow-remap439b-db): entries emit --maps 1642,1643,1220,1116,2222,870,2444,2601 --template-spawns mine
--remap-large-entries 3 --skip-smart-scripts --content-entries remapped; delta emit --only-entries-from-template-sql <02>
--remap-large-entries 3 --maps (same 8) --low-maps 1642,1643,1220,1116,2222,870.

Emitted 02 file, rows per table (every INSERT/DELETE key within 8200000..8399999; grep for 9xxxxx/1687767 keys empty):
creature_template 35, _difficulty 23, _model 79, _addon 10, creature_equip_template 2, _movement 3, _locale 30,
creature_loot_template 7, creature_queststarter 5, npc_vendor 0, creature_text 0.
Slice DB after boot1 matches exactly; creature: 35 distinct ids / 431 rows; 431 rows in the guid block.

Baseline (before restart): Loaded 538266 creatures; DBErrors.log 3835 lines.
boot1: both files applied once (updates rows present, 2 "Applying update" lines); Loaded 538697 (= 538266+431); DBErrors 3835.
boot2: 0 "Applying update" lines for these files; Loaded 538697; DBErrors 3835.
0 DBErrors lines naming 82xxxxx/83xxxxx or the block guids.
