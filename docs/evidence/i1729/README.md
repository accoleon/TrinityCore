# Item 1729: The Venomous Abyss raid finder wing guides (wing 3316)

- `compile_dungeon_guide.patch`: root-repo patch of `tools/dungeon-guide/` (the `wing LFG_DUNGEON_ID | name` block of a
  `raid` file, its SQL, README and tests) and `dungeon_guides/README.md`. `git apply` from the root repo.
- `the-venomous-abyss.guide.patch`: root-repo patch of `dungeon_guides/the-venomous-abyss.guide`: the wing 3316 guide.
  Compiled with the patched compiler (the slice's world DB as `--db`, the other guide files left out of `--dir`) into
  `sql/updates/characters/master/2026_12_10_07_characters_bot_dungeon_guide_venomous_abyss_wings.sql`.
- `wing-3316.check` / `.check.out`: no Zygor row for map 3004, the native wing guide is the map's only guide, loaded by
  the raid finder instance.
- `run1-wing1-sj.txt`: the wing1-sj roster (item level 328, `docs/evidence/i1710/wing1-sj.stage`), instance 1: zone-in
  to Nek'zali, the kill, the walk to The Twin Fangs and their kill.
- `run2-reference-kq.txt`: `3470-raid-finder-nekzali-goal-raiding.stage` (root `docs/reference/wcl/3470-raid-finder-nekzali.stage`,
  raid block stripped, goal raiding) staged `--suffix kq`, instance 2: zone-in to Nek'zali, two wipes.
- `release-sj.stage`: goal none for the wing1-sj roster after its run.
- `scripts/wing.py`: the reader of both run files (bots-events.sqlite, read-only).
