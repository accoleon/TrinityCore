# Item 838: structured log text migration, last part

Slice slice-i838 (branch slice/slice-i838 off bots 163f6d7923f3), binary rev fec2c1935ac7 (stack.sh rev: ok).

- `acceptance.sql` / `acceptance.out`: the store queries for observables 1-3 (run 3, label `fixed`).
  1. `Debug.startup.<type>`: one row per loader, `n_with_guid` = 0 on every row.
  2. `Pool.login`: requested 5 = attached 5 = holder_queued 5 = holder_ready 5 (four bots logged in at boot + one `step_relog` relog of guid 45).
  3. `.bots teleport Halsey Darnassus` wrote `Travel.executor.map_change` (guid 9, from_map 0 to_map 1).
  `.bots navlinks reload` wrote `Debug.startup.navlinks` with `phase` reload, `by` gm (the boot's is `phase` startup).
- Observable 4: `observe slice-i838 logs --log Bots.log --since-boot --match count --grep 'login holder|Bot guide maps|Bot conditions|Dungeon guide key|BOTPERF|MAP CHANGE|persisted rotation|Known quest defect'` = 0 for every alternative, exit 1. The first 40 Bots.log lines: see RAW-WINDOWS.md.
- `root-docs.patch`: diff for the root repo's docs/bot-events.md and docs/structured-log-design.md (`git apply -p1`).

Call sites with `TC_LOG_*("bots"...)` before -> after (git grep, src/):
```
game/Bots/BotAI.cpp 24 -> 23
game/Bots/BotCombatMetrics.cpp 7 -> 6
game/Bots/BotDungeonMgr.cpp 7 -> 2
game/Bots/BotGearMgr.cpp 1 -> 0
game/Bots/BotGuideCondition.cpp 4 -> 0
game/Bots/BotGuideMgr.cpp 37 -> 25
game/Bots/BotHealPredict.cpp 1 -> 0
game/Bots/BotMgr.cpp 57 -> 42
game/Bots/BotPerf.cpp 3 -> 0
game/Bots/BotPoolMgr.cpp 21 -> 14
game/Bots/BotQuestMgr.cpp 175 -> 143
game/Bots/BotRotationMgr.cpp 72 -> 60
game/Bots/BotSpecMgr.cpp 3 -> 1
game/Bots/BotSteer.cpp 1 -> 0
game/Bots/BotTalentMgr.cpp 3 -> 0
game/Bots/BotTargetMgr.cpp 6 -> 1
game/Bots/BotTravelMgr.cpp 9 -> 6
game/Bots/BotVendorMgr.cpp 1 -> 0
game/Bots/BotWedgeMgr.cpp 3 -> 2
game/Entities/Player/Player.cpp 7 -> 0
game/Entities/Player/SceneMgr.cpp 1 -> 0
game/Handlers/CharacterHandler.cpp 4 -> 0
game/Spells/Spell.cpp 1 -> 0
game/Spells/SpellEffects.cpp 3 -> 0
scripts/DragonIsles/zone_the_forbidden_reach.cpp 1 -> 0
scripts/EasternKingdoms/Gilneas/gilneas_chapter_1.cpp 13 -> 0
scripts/Spells/spell_evoker.cpp 4 -> 0
scripts/Spells/spell_paladin.cpp 2 -> 0
```
