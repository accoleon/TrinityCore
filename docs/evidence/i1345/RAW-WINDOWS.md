# Raw windows for docs/evidence/i1345 (item 1345)
Archive: stacks/evidence-archive-2026-12-02/docs/evidence/i1345/

Final build 5f1f17fc7e96 (cast_spots spots + floor-from-above + steering-blocked spot drop + shortest step for a
point hazard); `observe slice-i1345 check --since-boot acceptance.check` 9/9 PASS. Three parties (Ka, Kb, Kc: Protection
Warrior, Holy Paladin, 3 Frost Mages, level 90, gear90.sh), each in its own instance copy of Den of Nalorakk, pulled
onto the Grizzled Warbringer pack at (4934.54, -4851.01, -32.68) with pull.sh.
- f212fd3461ffd9b0b9080df6cae974d2  Server-final.log - 26 `Spell::prepare: spell id 1246986 source 245146`, 26
  `Poison Spear Volley from ... spears thrown by entry 245148`, 122 `Spell::prepare: spell id 1247030 source 245148`
- f4fe75024726447feb34b486068b25a7  Bots-final.log - `loaded 3 spell area rows (bot_hazard_spell_area: 1 cast_spots)`,
  26 `cast_spots snapshot: ... casts 1246986 (0 ms into a 2000 ms cast)` lines naming each spot
- 5ade7f02ac4b5dccd26892d1cee61a08  bots-events.sqlite - every boot of the slice; the final boot is t >= 1796243908723
  (volleys-final.txt: `volleys.py bots-events.sqlite --since-ms 1796243908723`). Earlier boots in the same file:
  t 1796242880000-1796243130000 first two builds (no floor fix: escape_too_far rows with rejected_path 11-24, path_z
  -54..-64 under the bot's -32.7), t 1796243420000-1796243660000 floor fix only (28 volleys, 30 hits, 3 kills)
- 6f6d059afc726654bed652596a7536f0  check-final.txt - the PASS table

Baseline: stacks/evidence-archive-2026-12-02/docs/evidence/i1246/bots-events-run3.sqlite
(78d598548b7988ad408026a038dfcae1), tallied in volleys-baseline-i1246-run3.txt.
