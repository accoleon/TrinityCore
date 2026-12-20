# i1903h - Thornclaw Gatherer Rotten Supplies, Earthquake as a ground hazard, cleared staging spares Nanea (item 1903)

Reference: run 26582959 (Warcraft Logs Rq8vjW6TXLaMwYPA#1, +24), `tools/wcl-ref/wcl-ref events 12825 --difficulty m+ --ref
'Rq8vjW6TXLaMwYPA#1' --ability 1297698,1297699,1297700,1297701`. Earlier set: docs/evidence/i1903f/README.md.

## Causes found (before the change)

- **Earthquake ticks (145 in i1903f, run_id 3-4).** Two separate causes, both read from the i1903f telemetry:
  1. During the trial a melee bot standing in a patch next to Nanea refused every escape: `Combat.spacing.step_back
     what=escape_too_far limit_yd=5.5 in_melee=true chosen=refused safe=0` (BotAIHazard.cpp: the hold relaxation ran only
     for data-row hazards and boss encounters; Nanea is neither, so a melee bot kept melee and stood in the patch; bot
     117 run 4: 7 ticks at 1 s while refused).
  2. Once Nanea is beaten she turns immune to players; `BotHazard::ClassifyAreaTriggerHarm` asked
     `caster->IsValidAttackTarget(bot)` and called every Earthquake patch `FriendlyCaster`, so the hazard cleared
     (`Combat.avoid.hazard what=clear` at the fight end) while the patches (30 s) and their aura 1247367 (infinite
     duration, removed only on leaving the areatrigger) still ticked: bot 112 run 4 walked by its follow into the second
     patch after the fight and took 29 ticks there, never moving.
- **Thornclaw Gatherer 241813**: no AI (AIName ''), no areatrigger rows for 43133.
- **ClearPathTrash** killed Loa Speaker Nanea x3 (unit_flags 832: IMMUNE_TO_PC|IMMUNE_TO_NPC until her trial).

## Changes

- `BotHazardMgr.cpp` `ClassifyAreaTriggerHarm`: a caster that fails the attack test is `FriendlyCaster` only when the
  harm is a template action (the core gates those on the same test) or the caster's faction is not hostile; a trigger
  whose harm is its creating spell or its script stays a hazard while its caster is hostile.
- `BotAIHazard.cpp`: a lasting ground area (areatrigger or dynamic object, not the victim) gets the same hold
  relaxation as a data-row hazard or a boss fight: a melee bot may leave melee, a ranged one goes to its cast range.
- `BotStageMgr.cpp` `ClearPathTrash`: a creature immune to players is never path trash; the stage reply lists them
  (`spared (immune to players): ...`).
- `2026_12_19_06_world_den_of_nalorakk_thornclaw_rotten_supplies.sql`: Gatherer SmartAI (Rotten Supplies 1297699 at a
  random player, first 7-13 s, every 17-18.2 s; on its hit Rotten Ground 1297700 at the player), areatrigger 43133
  (4 yd sphere, template action CAST 1297701 on enemies, removed on leaving).

## Run (slice i1903h, telemetry run_id 3, build 08588c0c3a0)

Five parties staged at once: A `den-nanea.stage` (Mythic 23, `cleared 3207,3208`), B/C `den-from-sentinel.stage`
(Mythic, `cleared 3207`), D/E `den-key10.stage` (Mythic Keystone +10 from the entrance, affixes 148 9 10: the Gatherer packs
live 52-245 s, past two Rotten Supplies cycles; +2 packs die before the second cycle).

### Cleared staging

`den-nanea-A.stage.out`: `trash killed 110 (...)`, no 244889 in the killed list; `spared (immune to players): 241805
Avatar of Starvation x6, 241808 Territorial Matriarch x1, 244889 Loa Speaker Nanea x3`. Copy A's trial ran: `engaged,
trial abilities scheduled`, 1 Earthquake cast (2 patches), `beaten`. The Ruthless Totemcaller / Bonded Beasttamer pack is
still killed: it is ordinary trash on the path from Sentinel of Winter to Nalorakk (spawns 11000468/642/644/645 at
4617-4701, -4849..-4922, 300 yd from the arena at 4986 -4845; no instance-script link, no guide reference, unit_flags 64,
not immune to players), so no generic rule spares it without sparing all path trash; `cleared 3207` plays it.

### Earthquake ticks per bot (1247367 periodic), before (i1903f) and after

| copy | before (i1903f) | after (i1903h) |
|---|---|---|
| i1903f B / i1903h A | Kukokarn 15, Saedragliax 11, Tretrarreis 14, Tuflashor 20, Viadok 17 (77) | 0, 0, 1, 1, 1 (3) |
| i1903f D / i1903h B | 3, 3, 3, 30, 1 (40) | 0, 0, 0, 0, 0 (0) |
| i1903f E / i1903h C | 1, 7, 7, 7, 6 (28) | 0, 0, 1, 0, 0 (1) |
| total | 145 ticks, 6 patches: 24 per patch | 4 ticks, 6 patches: 0.67 per patch |

Retail: 13 hits in one 97 s trial (6 casts, 12 patches): 1.1 per patch. Ratio after / retail 0.6 per patch.

### Per-creature spec, retail vs ours

| creature | ability | retail | ours (i1903h) | ratio |
|---|---|---|---|---|
| Thornclaw Gatherer 241813 | Rotten Supplies 1297699 first | 7.3-13.5 s after the pack's first event (pack 1: 28.7-34.3 s, first events 20.8-27.0 s) | 6-13 s after the copy's first damage on it (28 Gatherers, D and E) | 0.9-1.0 |
| | Rotten Supplies interval (per Gatherer) | 17.0-18.2 s (packs of 6 and 4 cycle together: 17.4, 17.0, 17.0, 18.2 / 17.7, 18.2, 17.0) | 17-19 s (24 intervals; one 209 s gap across copy D's wipe) | 1.0 |
| | Rotten Supplies hits | 106 hits, 20 Gatherers (median life 90 s), 1 target per hit | 53 hits, 28 Gatherers (life 4-63 s at +10), 1 target per hit | - |
| | target | other 84%, tank 16% | other 77%, tank 23% (12 of 53) | - |
| | Rotten Ground 1297701 ticks per puddle | 20 ticks / 106 puddles: 0.19 (173 applications) | 34 ticks / 51 puddles (51 `casts spell 1297700`): 0.67; the hazard is seen (`Combat.avoid.hazard source=Rotten Ground` x1154) | 3.5 |
| Loa Speaker Nanea 244889 | Earthquake 1247367 ticks | 1.1 per patch | 0.67 per patch | 0.6 |
| Ruthless Totemcaller 245143 | Magma Totem 1246820 | every ~15.8 s from 0 s | 2 casts (B, C), 2 totems, Searing Magma 1246821 2 casts | - |
| Bonded Beasttamer 245145 | Reposition 1266207 | first 0.0/26.6/41.3 s | not reached (dies before 20 s on Mythic 0) | - |
| Avatar of Determination 241869 | Glacial Tomb 1241463 | first 680 s | not reached: copy E was at Sentinel of Winter's step (18 pulls), D at The Hoardmonger's, when the run was cut | - |

## Next

- Glacial Tomb 1241463 and Bonded Beasttamer Reposition 1266207 are still unmeasured: Reposition's first cast is 20-33 s
  and the Beasttamer dies by 16 s on Mythic 0 (copies B, C); a +10 key run reaching the Totemcaller pack and the
  Avatars of Determination (spawns 12195065/12195086) measures both.

- Rotten Ground ticks per puddle are 3.5x retail: the puddle lands 1 s after Rotten Supplies (missile) under the hit player,
  who takes its first tick before the hazard scan moves it. A `bot_hazard_spell_area` row (or a pending-impact note on the
  1297699 missile) would move the target before it lands.
- Copy D wiped (10 deaths) and released at the entrance; four Gatherers (spawn 11000562 and its pack, guid ...0053/55/4F/51)
  stayed engaged out of reach (`Combat.target.unreachable` path_type 4, 119 yd) and their SmartAI retried Rotten Supplies
  every update on a target out of line of sight (`result 71` SPELL_FAILED_LINE_OF_SIGHT x43459 in Server.log). The
  SmartAI cast retry is the core's for every CAST row; the engaged-out-of-reach Gatherers after a wipe are the run's
  wipe recovery, not this change.
- Creature GUID counters collide across instance copies (`Creature-0-1-2825-0-241813-0000000053` exists in D and E):
  any per-creature telemetry query groups by the victim's copy as well as the GUID.
- Melee bots next to a patch edge re-issue a small hazard step every 0.3-0.5 s without moving (copy A Saedragliaxa:
  76 `Combat.avoid.hazard what=ground` in 29 s at 5.7 yd from the centre, `keeps_posture` 1); they take no tick there.
