# Run 50: Affliction and Windwalker default builds = the highest-median Nek'zali raid finder loadout group (>= 10 players)

Migrations: `2026_12_09_21_..._hero_tree_best_default_builds.sql` (affliction-default: Hellcaller, 22 players, median 154792; windwalker-default: Conduit of the Celestials, 13 players, median 180811)
and `2026_12_09_22_..._bot_rotation_windwalker_invoke_xuen.sql` (Windwalker rotation = run 49's file + one rule `cast 123904`).

Windows: `before.stage` / `after.stage`, 180 s from the first dummy hit (`dummy_mix.py` of run 45). The stage's own `.bots target ... victim spawn 850249` ran before the dummy's grid was loaded and did nothing; each bot was
pointed at the dummy by hand afterwards, and a window starts at the first dummy hit after that.
`dummy-before.txt` (Affliction 67005 dps, Windwalker 54453), `dummy-after.txt` (Affliction 51039, Windwalker 50394 without the rotation rule, 45480 with it).

Keystones: Hellcaller's Wither 445474 ticks (17.4% of the Affliction damage); Hellcaller's other nodes are aura modifiers (no hit of their own). In the Conduit of the Celestials tree the keystone entry is Invoke Xuen 123904
(known); the core overrides it to Celestial Conduit 443028 (`cast` event `override` 123904 -> 443028), and Unity Within 443589 overrides that to 443591. Celestial Conduit ticks hit the dummy with 443038 (14 hits, 3.2%).
