# i1903n: Den of Nalorakk +2, the Spirit of Hunger / Territorial Matriarch wipe and the wipe recovery (item 1903)

Base: slice/i1903k 986dcf791f1. Stage `docs/evidence/i1902a/den-key2.stage`, two parties per round (`--suffix`), no GM
command after the keystone is inserted. Raw windows: `RAW-WINDOWS.md`.

## Trace of the i1903k wipe (offline, `$RUNTIME_ROOT/evidence/i1903k/bots-events-i1903k.sqlite.zst`)

1. **The i1903k runs had no pull route.** run_id 3 and 5 ran binaries b697fff8bb9 / 1637ef1544e8, neither of which
   contains `BotDungeonMgrRoute.cpp` (3d8fca81a15 is not an ancestor; no `pull.route` row in either run; pickers are
   `walk_clear` 44, `engaged` 8, `guide` 2, `proximity` 2, never `route`). The slice/i1903k head 986dcf791f1 is
   rebased onto the route and does carry it.
2. **Without the route the wiping pull is guide chain 21 whole: 19 spawns, 23 creatures.** Party d pull 7
   (`picker walk_clear`, head Spirit of Hunger, `pack 19`): `ChainBegin` took every spawn of
   `bot_dungeon_pull_chain` chain 21 = route pulls 10 + 11 + 12 (14 spawns) plus 5 spawns the reference walks past
   (11000541, 11000565 a second Spirit of Hunger, 11000622, 11000625, 11000620). `chain gathered` 26.4 s, 23 alive,
   `stop_yd 154.5`, hold spot dropped at 154.8 yd. The tank's 201 yd `fight_walk ... chase` is this gather walk.
   With the route, `ChainBegin` skips the creatures the route walks past (`RouteWalksPast`): the chain is 14 spawns.
3. **The Matriarch on non-tanks: Starvation Effigy engages the whole instance.** SmartAI 245567 id 1 (2026_11_27_02)
   is `Just Summoned - Set In Combat With Zone`; `CreatureAI::DoZoneInCombat` engages every living player on the map.
   During party d's gather each Spirit of Hunger's effigy put a member waiting on the trail into combat
   (`pull.engaged Starvation Effigy victim Saedragliaxd` at +6.6, +16.5, +23.0 s of the gather) while the tank was
   up to 154 yd away gathering, so the party fought the chain's creatures before the tank held them.
4. **Feast of Misery 1238687** is not in the reference's interrupt table (`interrupts.spells`) and the reference took
   it on all 5 players (1238725: 95 hits over 4 casts); i1903k measured our hit at 1.04x the reference. Not a kick
   target; no interrupt change.
5. **Why the wiped party stalled.** Every wiped party (run 3 a, run 5 c, d) was put back in combat at the entrance by
   a Starvation Effigy 218-326 yd away (`rotation.engage started_by attacked Starvation Effigy distance 285.7` 3.8 s
   after the revive, party d). The party then held on `pull held why engaged` / `stuck false_combat
   tank_no_fightable`; run 3 party a sat 126 s at the entrance before the effigy's combat ended, run 5 c/d were still
   held when the slice was redeployed.

## Changes

- `sql/updates/world/master/2026_12_19_08_world_den_of_nalorakk_effigy_engage_range.sql`: the effigy's Just Summoned
  row engages the players within 60 yd (`SMART_ACTION_ADD_THREAT` 0 on `SMART_TARGET_PLAYER_RANGE` 0..60, the radius
  of its Insatiable Hunger 1238801, SpellRadius 48) instead of the whole instance.

## Runs

Elapsed = encounter opened minus the keystone `running` row. i1903d round 2 reached the Hoardmonger at 670 / 686 s.

| run_id | build | party | Hoardmonger pull elapsed | kill | deaths before the Hoardmonger | chain 21 gathered | wipes | last read |
|---|---|---|---|---|---|---|---|---|
| 2 | 986dcf791f1 (route; effigy zone combat) | a | 672.1 s | 47.4 s | 0 | 16 creatures, 27.4 s | 0 | pull 31 at 1096 s, 1 death (Viadoka) |
| 2 | 986dcf791f1 | b | 705.4 s | 47.5 s | 0 | 15, 29.6 s | 1 (route pull 24, 836-899 s), recovered | pull 28 at 1182 s |
| 3 | 4dd4e0044eb (+ effigy 60 yd) | c | 715.3 s | 45.5 s | 0 | 15, 30.1 s | 0 | pull 35 at 1307 s, 0 deaths |
| 3 | 4dd4e0044eb | d | 740.6 s | 50.8 s | 0 | 15, 30.4 s | 0 | pull 34 at 1214 s, 1 death (Terra Rumbler, 1289 s) |

Every route-built party cleared the Spirit of Hunger / Territorial Matriarch pulls (route pulls 7, 10-12) with no death.
Pickers: `route` 12-20 per party, `walk_clear` 2-3, `engaged` 8-11. No Starvation Effigy engaged a member farther than
60 yd in either run. `recovery.check` (run_id 3 boot): PASS 4/4.

## Wipe recovery seen (run_id 2, party b, no GM command)

Route pull 24 (route keystone 16, 21 creatures, reference 520-530 s) wiped party b at 836-899 s; the wipe latched at
862.9 s (`wipe detected dead 3`), members revived at the entrance 866-923 s, `wipe recover regrouped` at 899.2 s
(36.3 s), the guide reopened step 2 at 999 s, route pulls resumed at 1108.9 s and the rest of the pack died by
1160.3 s (`pull cleared pull_n 26`). The recovery works but costs ~300 s: the wiped pack stays in combat (one member
alive until 899 s; a Druid's Dreadful Wound 441812 and the Rune of Lingering 1287663 ticking from the dead casters
re-engage the revived members, `engage started_by attacked` 1.7 s after each revive) and, a dungeon creature never
leashing (`Creature::CanCreatureAttack` returns true on a dungeon map), it chases them toward the entrance.

## Next

- The route is the fix for the wipe itself; on a build without it (`picker walk_clear`) chain 21 takes 19 spawns.
  The Hoardmonger pull is 30-55 s later than i1903d round 2 (670/686 s): not traced here.
- The effigy change was not exercised by a wipe (run 3 had none); a wipe at a Spirit of Hunger pull on 4dd4e0044eb is
  what shows the revived members stay out of combat.
- Wipe recovery costs ~300 s when a member stays alive in the fight and dead casters' periodic damage re-engages the
  revived members (run 2 party b): candidates are the dungeon release waiting while a member still fights, or a
  dungeon creature leaving a target it has not reached for a bound. Either is a framework/core decision for the item.
- Revive point: `ReviveAtDungeonEntrance` uses `Player::GetDungeonEntrance` (4410.7, -4919.9), not the instance
  checkpoint the script moves (`checkpoint is now world_safe_locs 912190/912191`): after the Hoardmonger the run back
  is ~600 yd.
