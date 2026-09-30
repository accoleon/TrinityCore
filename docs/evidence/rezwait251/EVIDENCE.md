# Roadmap item 251 — a corpse waits only while a resurrection is *actually possible*

Slice `rezwait251` — stack `stacks/rezwait251`, branch `slice/rezwait251`, worktree


| sha | what |
|---|---|

## 0. Build proof — the binary is this tree's

`wow_stack op=build slice=rezwait251` (7 s incremental: `BotAI.cpp`, `BotRotationMgr.cpp`,

```
$ docker exec wow-rezwait251-worldserver /usr/local/bin/worldserver --version
TrinityCore rev. 33ea5c419fb6+ 2026-09-30 00:14:50 -0700 (slice/rezwait251 branch) (Linux, x86_64, Release, Static)
```


```
$ docker exec wow-rezwait251-worldserver grep -a -o -E "releases in|with no resurrection in sight|past Bot.CorpseRecovery.RezReachYards|carries resurrection|another instance of map|RezReachYards" /usr/local/bin/worldserver | sort | uniq -c
      3 RezReachYards
      1 another instance of map
      1 carries resurrection
      1 past Bot.CorpseRecovery.RezReachYards
      1 releases in
      3 with no resurrection in sight
```


## 1. The fixture






```
'Everard' resurrects with, out of its 163 known spell(s): out of combat 0 (0 = none), battle res 0 (0 = none)
'Levelbot' resurrects with, out of its 185 known spell(s): out of combat 0 (0 = none), battle res 0 (0 = none)
'Furybot' resurrects with, out of its 185 known spell(s): out of combat 0 (0 = none), battle res 0 (0 = none)
'Hadrian' resurrects with, out of its 174 known spell(s): out of combat 7328 (0 = none), battle res 391054 (0 = none)
```



```
Bot 'Trailbot': the run's party is gathered - 5 of 5 member(s) within 30 yd (map 34, pack none)
```


### 1.3 Fixture tuning, declared

|---|---|---|





```
Bot 'Trailbot' died on dungeon map 34: the dungeon death rule holds its corpse for 94.9 s because 'Hadrian' carries resurrection 7328 and stands 61.0 yd away (Bot.CorpseRecovery.RezReachYards = 150) before it revives at the dungeon entrance (Death.DungeonReviveAtEntrance = 1, group_can_rez = 1)
Bot 'Trailbot' came back by the dungeon death rule: it was dead for 94.9 s on map 34 and stands at the dungeon entrance (66.8, 0.8, -23.0) world_safe_loc 3599 (Death.DungeonReviveAtEntrance)
```



```
```







```
Bot 'Furybot' died on dungeon map 34: the dungeon death rule holds its corpse for 25.2 s with no resurrection in sight: the nearest carrier 'Hadrian' (resurrection 7328) stands 57.0 yd away, past Bot.CorpseRecovery.RezReachYards = 20, and a carrier that cannot reach the corpse is not worth waiting for before it revives at the dungeon entrance (Death.DungeonReviveAtEntrance = 1, group_can_rez = 0)
Bot 'Furybot' came back by the dungeon death rule: it was dead for 25.2 s on map 34 and stands at the dungeon entrance (66.8, 0.8, -23.0) world_safe_loc 3599 (Death.DungeonReviveAtEntrance)
```


```
```






## 7. Reproduction

