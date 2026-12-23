# Item 1988: the Eversong kill target that had no spawn

Migration `sql/updates/world/master/2026_12_23_94_world_eversong_rutaani_grovewarden.sql`.
Stage file `grovewarden.stage` (two level 81 Retribution Paladins at Zygor step 215), check file `i1988.check`,
event rows `events.tsv`, raw windows `RAW-WINDOWS.md`. Guids: Nielas 95, Alonsus 96.

| observable | Nielas | Alonsus |
|---|---|---|
| fight with the spawn | 10.2 s, lowest health 96% | 11.0 s, lowest health 83% |
| objective 459572 from the kill | event 2487 | event 2266 |
| item 253386 from that first corpse, objective 465229 | events 2488, 2489, 2493 | events 2267, 2268, 2273 |
| quest 86742 turned in at 236903 | event 2526 | event 2396 |

- No `mechanic_skip` for 459572; `mechanic_skip` for 465228 (creature with no spawn) as expected.
- The item drops from the first corpse although its objective is sequenced: the quest names the item in
  `quest_template.ItemDrop1`, so `Player::HasQuestForItem` allows it when the loot is filled, before the kill
  credit. The bot's `quest_item` loot pass takes it once the objective opens.
- Quest 86743 (steps 217-218) did not block: the cursor skipped it.
- Alonsus's step 215 closed 77 s after the kill: the ready gate held it to drink (no water), until the
  respawn attacked it.
