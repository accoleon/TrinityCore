# Retribution paladin and Arms warrior damage, 12.1 class set bonuses (slice i1385ra)

| file | what |
|---|---|
| `wcl-spec-mix.txt` | retail: `../run31-caster-rotations/spec_mix.py` for both specs on Nek'zali (3470) and Ula'tek (3492), raid finder, the 10 lowest ranked |
| `wcl-nekzali-ret-per-hit.txt` / `wcl-nekzali-arms-per-hit.txt` | `../run37-affliction-beast-mastery/wcl_per_hit.py` on Nek'zali: each spell's mean hit over Final Verdict's / Mortal Strike's, hits per minute |
| `wcl-ulatek-per-hit.txt` | the same on Ula'tek; its paladin half used reference 85256 (no Retribution player casts it) and holds no rows |
| `dummy-before.stage` / `dummy-before.txt` | the bots tip binary: one Retribution paladin, one Arms warrior (wing1-bf gear, default builds) at the Raider's Training Dummy (spawn 850249); `.bots target ... victim spawn` gave them no swing |
| `dummy-after.stage` / `dummy-after-classset.txt` | the class set scripts and the staged victim's swing, old rotations |
| `dummy-after-rotation.stage` / `dummy-after-rotation.txt` | plus the new rotations (`dsl/native/`) |
| `dummy-arms-after-rotation.*`, `dummy-arms-mow-15pct-step.txt`, `dummy-arms-after-mow-prd.*` | the Arms warrior alone 2 yd from the dummy: Heroic Strike every global cooldown (Master of Warfare at 100%), then at 15% per attempt, then at a 15% pseudo-random average |
| `dsl/native/70_retribution.dsl`, `71_arms.dsl` | the changed rotations, compiled into `sql/updates/characters/master/2026_12_09_15_characters_bot_rotation_retribution_arms.sql` |
| `wing1-ga.stage` -> `pull-encounter-1-wipe.txt/json` | run 35's wing 1 roster under suffix `ga`, binary ed1e3405ef (Heroic Strike above Mortal Strike, Master of Warfare at 100%): Nek'zali wipe at 9:10 |
| `wing1-gc.stage` | suffix `gc` (raid formed; its run was ended by the Master of Warfare restart) |
| `wing1-gd.stage` -> `pull-encounter-5.txt/json` | suffix `gd`, binary b05ccb60a7 (built from its tree; banner 2af27dd5d9+): Nek'zali kill in 349.3 s |
| `dummy-holy-4pc.stage`, `dummy-after-arbiter.stage` / `dummy-after-arbiter.txt` | binary c4792eeac8: the Retribution paladin after Divine Arbiter's area effect skips the primary target; the Holy paladin's Judgment procs |
| `class-set-procs.check` / `.out` | one line per class set script, read on binary c4792eeac8's boot |

The logout crash (`.bots logout` from a stage file of a bot inside its raid instance), from `coredumpctl` + gdb on
`stacks/active/i1385ra/deploy/worldserver`: `Unit::RemoveFromWorld` <- `Player::RemoveFromWorld` <-
`Unit::CleanupBeforeRemoveFromMap` <- `Unit::CleanupsBeforeDelete` <- `WorldSession::LogoutPlayer` <- `BotMgr::LogoutBot` <-
`BotMgr::LogoutBotByName` <- `HandleBotsLogoutCommand` <- `BotStageMgr::RunCommand` <- `BotStageMgr::Update` (world thread).
