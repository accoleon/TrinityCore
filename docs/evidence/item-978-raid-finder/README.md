# Item 978 - core raid finder (slice-i978)

Raid finder wing: Arcing Aqueducts, LFGDungeons 2847 (map 1530, DifficultyID 17, 2/5/18, ContentTuning 3450
MinLevel 30). 1290 (ContentTuning 949, MinLevel 255) and 1925 (ContentTuning 618, level 45 only) cannot be
joined at 90. With `Bot.Dungeon.DungeonId = 2847` the 25 level-90 bots queued with no lock (`dungeon-status-raid.txt`;
Sarsam at level 4 read "the level is below its band" before `.character level`).

- `raid.check` / `raid.check.out.txt`: `observe slice-i978 check --since-boot raid.check`, 7/7 PASS.
- `made-lines.txt`: the `lfg.group.made` line from `LFGMgr::MakeNewGroup` and the template load line.
- `template-rejects.txt`: the only `lfg_dungeon_template` rows the load rejects (dungeons 18 and 165,
  "coordinates for wrong dungeon"; both pre-date this item). No row was rejected for an unusable teleport target.
- `counterfactual-locks.txt`: Den of Nalorakk 3052 and 3051 are locked for level-90 bots
  (`LFG_LOCKSTATUS_HAS_RESTRICTION`, the MapDifficulty condition): MapDifficulty 5633 (Normal) needs
  PlayerCondition 137589 and 5836 (Heroic) needs 137600, "This dungeon is not currently available on <difficulty>
  difficulty." (world-state expressions 49510 / 49511). 3053-3055 carry the same 137589 condition or 155234.
  The 5-player counterfactual was not run.
