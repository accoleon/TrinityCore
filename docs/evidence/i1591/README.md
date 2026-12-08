# Dragon Isles pack spawns that duplicate our own spawns, by Wowhead retail points

Input: the slice's map-2444 `creature` rows and templates (`spawns.raw`, `tmpl.raw`, not committed; the
`SELECT`s are in `load.py`'s caller notes below), the Wowhead page cache (`$RUNTIME_ROOT/cache/wowhead/npc`;
`fetch.py` loaded the 48 hostile creatures with both our and pack spawns that had no page), and LoreWalker's
map-2444 `creature` rows (`lw1215-mysql`, read-only, `lw.tsv`).

- `load.py`: spawns, per-creature Wowhead points in world x/y on fitted floors (the item-1399 floor fit), the
  hostile test (FactionTemplate EnemyGroup player bit).
- `assign.py <dir> 40`: per hostile creature with both our and pack spawns, our spawns (every guid outside
  99000002..99037263) are matched one-to-one to the retail points (min-cost, 2D, at most 40 yd), then the
  pack spawns to the points left; a pack spawn left unmatched while a point within 40 yd of it is held by one
  of ours is removed. Output `removed.tsv` (250), `entries.tsv` (55 creatures), `zones.tsv`.
- `totals.py` -> `entry-totals-vs-lorewalker.tsv`: per creature with a removal, map-wide spawn counts before,
  after, and in LoreWalker.
- `check_lw.py R`, `spot.py <dir> x,y,R ...`: local counts vs LoreWalker.
- `acceptance.check`: the migration applied, the camp counts, the staged bot's quest rewarded.
- `partstest-step489-timeline.txt`: the staged bot's step-489 events (telemetry).
