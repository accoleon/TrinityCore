# Item 743 evidence

- `compile_guides.patch` - the compiler change (apply with `patch -p1` from the repo root): `raceclass('X')` and `raceclass{...}` calls, fractional `level < 10.50`, `condition_valid` header capture, `bot_guide_valid` + shared `bot_condition` ids in routes.sql. A slice cannot edit `tools/`, so it ships as a patch.
- `test_item743.py` - offline tests (goes to `tools/guide-compiler/tests/`).
- `743.check` - `observe <slice> check --since-boot` acceptance (9/9 PASS on slice-743).
- Pre-state oracle for guid 35 (Voidmage, L90 Human Mage): `character_queststatus_rewarded` quest 86522 = 0 rows, `character_achievement` 42045 = 0 rows (read before the counterfactual rewarded 86522 through `.bots quest reward`).
- Offline: all 332 `condition_valid` texts of Guides-Retail/Leveling compile with 0 unparsed (kinds: class 139, race 87, level 190, chromie_time 145, quest_completed 100, quest_active 4, achievement 5).
