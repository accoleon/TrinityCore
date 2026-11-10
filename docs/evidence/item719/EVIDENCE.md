# item719 - a rest is never held where the core deals environmental damage

Slice `slice-i719`, bot Halsey (guid 9, Protection warrior, level 19). The oracle is the core's own
`Combat.death.environmental` rows inside each rest window (`rest-windows.sql`, output `rest-windows.txt`)
and the bot's position from `.bots position`. Raw windows: `RAW-WINDOWS.md`.

## The change

- `RestSpotHarmAt` / `RestSpotHarm` (BotQuestMgr.cpp, anonymous namespace): the core's own conditions from
  `Player::UpdateLiquidMirrorTimerFlagsOnPositionChange` and `Player::UpdateMirrorTimers`, evaluated on
  `Map::GetFullTerrainStatusForPosition`: `breath` (any liquid, `LIQUID_MAP_UNDER_WATER`, or
  `SPELL_AURA_FORCE_BREATH_BAR`; none with `SPELL_AURA_WATER_BREATHING` or the breathing-disabled security),
  `lava` (Magma, in contact, `LiquidType.SpellID` 0), `fatigue` (DarkWater, not on a taxi or transport, no
  WMO `IgnoreFatigue`, no vehicle seat `NoFatigue`). Slime is not harm. A player the core treats as immune
  (`Player::IsImmuneToEnvironmentalDamage`: dead, GM, on a taxi flight) is never harmed.
- `FindRestSafePoint`: breath tries the surface straight above (vmap line of sight, harm none at the
  liquid level); otherwise a ring search nearest first (5..30 yd, 8 then 12 bearings): a vmap floor on the
  bot's level, harm none at that point, a complete `PATHFIND_NORMAL` walk.
- `RestInPlace` returns false when refused. A harmful spot moves the bot (`rest moved:` line,
  `Combat.rest.moved` row with the window's `rest_id`); the hold starts when the move has ended and the
  harm helper answers none. No safe point, or no progress for 5 s, refuses (`rest refused:` line,
  `Combat.rest.refused` row), remembered for 30 s within 10 yd. The target layer's `Kind::Rest` then falls
  through as a Yield; the forced rest clears its deadline; `.bots rest` replies
  `Bot 'X' refused the rest: <harm>, no safe point in reach.`
- `Combat.rest.end` and its field order are unchanged.

## Staging notes

- Every staged rest is `.bots rest` first, then `.bots teleport` (the brief lists teleport first). The
  reverse order loses the spot: Halsey's own travel moved it 20 yd in the half second between the two
  commands (run 1, Burning Steppes), and on map 1481 the start fast-forward (`TryStartFastForward`, reached
  only after the forced-rest block returns) teleported it to Stormwind within the window (run 1, rest_id 1:
  5 lava rows and then the map change). With the rest held first, neither runs.
- A bot on a taxi flight is immune to environmental damage (`UNIT_STATE_IN_FLIGHT` is
  `UNIT_STATE_UNATTACKABLE`), and `.bots teleport` keeps the taxi state: runs 1 and 3 held Halsey 240 s at
  -8 yd under water with 0 drowning rows. Each staging below was taken with Halsey off a taxi (the
  `rest spot:` DEBUG line reads `immune 0`). The first fix build (run 4) cleared the motion master of such a
  bot and the flight generator finished the taxi by teleporting it to the Ironforge flight master; the harm
  helper now answers none for an immune bot.

## Results (rest-windows.txt)

| case | build | run / start_id | window ms | type-3 rows | type-1 rows | moved | end reason | position |
|---|---|---|---|---|---|---|---|---|
| A baseline | 381fd13316 (= tip c39e7522ea code) | 5 / 5727 | 16 212 | **11** (1/s from 2.2 s) | 0 | 0 | died (lava), revived | (639.6, 2489.6, -78.4) |
| B baseline | 381fd13316 | 5 / 5919 | 187 525 | 0 | **6** (from 178.5 s) | 0 | died (drowning) | (-8672.9, 1110.4, -8.0) |
| A fixed | b3fd96dfba (final) | 7 / 9914 | 60 810 | **0** | 0 | 1 (lava, ring, 5.7 yd) | step changed (rest over) | (636.3, 2485.8, -75.6) at +15 s and +45 s |
| B fixed | b3fd96dfba | 7 / 7577 | 240 024 | 0 | **0** | 1 (breath, surface, 8.0 yd) | step changed | (-8672.9, 1110.4, 0.0) at +10 s and +205 s |
| B fixed, 2nd | b3fd96dfba | 7 / 8690 | 240 981 | 0 | **0** | 1 (breath, surface, 8.0 yd) | health reached the line | (-8672.9, 1110.4, 0.0) at +10 s |
| C | - | - | - | - | - | - | **not run** (below) | - |
| D fixed | b3fd96dfba | 7 / 9709 | 30 750 | 0 | 0 | 0 | health reached the line | dry, Stormwind Trade District |

Also on build 93ac93149b (run 6 / 6986): A fixed, 60 067 ms, 0 type-3 rows, moved 5.4 yd to
(638.3, 2484.8, -76.4); the map change at the window's end leaves from (639, 2486, -77).

The `to` points of A have no magma: from `maps/1481_30_27.map`, (638.29, 2484.77) has liquid level
-78.25 under the ADT ground -77.53 (the core's `GridMap::GetLiquidStatus` answers no water), and
(636.33, 2485.81) is outside the liquid height map (no water). Both bots stood above them at z -76.4 / -75.6.

## C (counterfactual) - not run

`.bots aura <bot> <spellId>` (BotCommands.cpp:2369, `HandleBotsAuraCommand`) only reads an aura
(`aura 7178: absent`); it applies nothing. `.aura` is refused by the slice rules and the brief lists no
staging line for it, so Water Breathing (aura 82) could not be put on the bot by the named method. The
attempt (run 7 / 8690) is the second B run above. The water-breathing branch (`breathes` false ->
harm none -> no move) is covered by code review only.

## Live verification plan on the slice (run 7 = final build)

- step 1: `match` (the slice's binary rev = its tree HEAD).
- step 2: `lava_max_per_rest=0 drown_in_rest=0` (run 5, the baseline: `lava_max_per_rest=11 drown_in_rest=6`).
- step 3: `0	rest refused:`.

The plan's step 2 attributes a tick to the latest `Combat.rest.*` row before it; the new
`Combat.rest.moved` and `Combat.rest.refused` rows are `rest` rows too, so a tick after a move is
attributed to `moved:<id>` and not counted. Counting `w NOT LIKE 'end:%'` keeps the whole window.
