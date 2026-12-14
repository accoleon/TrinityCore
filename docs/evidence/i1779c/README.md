# Spread and Stack orders on the controller's order board: raid finder Sszorak (3420), Raging Crosswinds

The positions lane (`src/server/game/Bots/BotPositionPlanner.{h,cpp}`, world side `BotPositionOrders.{h,cpp}`) adds two
order kinds at the end of `BotOrder::OrderKind`: `Spread` and `Stack`.

- **Need**: an aura on a member whose expiry lands an area spell round the bearer: a `bot_hazard_spell_area` aura row,
  except a row that leaves a creature behind (`gather_entry`) and the encounter's own carried aura (Nek'zali's Essence
  Rend), which keep the bearer's own choice (`BotPositionOrders::PlansCarriedRow`). An area whose spell shares its damage
  (`SPELL_ATTR0_CU_SHARE_DAMAGE`) is a stack, any other a spread.
- **Spread** (`PlanSpreads`, `ChooseSpreadSpot`): every bearer of the party gets one spot it reaches before the expiry
  (run speed x (time left - 1.5 s)), clear of every other member and every other bearer's spot by the area, both combat
  reaches and 3 yd; candidates are its own place, rings round the boss (to 38 yd) and rings round the bearer, ranked by
  walk + 0.35 x yards from the boss; the world answers walkability (`BotAI::WalkOutSpotUsable`); the bearers with the
  least reach are placed first; with no clear spot the one with the fewest members inside.
- **Stack**: the bearer holds still (its own order); the nearest non-tank members that reach it before it lands get a
  `Stack` order onto that one point.
- **Executor**: acknowledgement at the top of the bot's tick (`AckPositionOrders`: accepted, refused dead / stunned); the
  bearer walks under the Hazard movement owner (`BotAI::ExecuteCarriedOrder` inside `UpdateCarriedAreaAvoidance`, refused
  range while it cannot reach the spot in time, fired on arrival); a stack member under the Soak owner
  (`UpdateEncounterStack`). A `bot_encounter_walk_out` rule on the bearer's own aura (Sszorak has one) is passed over while
  the controller places that aura (`CarriedPlacedByController`).
- **Outcome**: 500 ms after the expiry, from the bot's position when the area landed (`Spell::_cast` reports every hit of
  the area spell; `Lane::NoteLanding` records the bot's own hit with its position, and hits on other members within the
  area's reach of it): `landed` within 2.5 yd of the spot, else `missed{range}`; `hits` / `other_hits` on the outcome row.
  An aura that ends early is `cancelled{need_gone}`, a fight that ends first `cancelled{window_closed}`.
- **Reassignment**: a spread refused for range, unanswered (`refused{unknown}`) or stunned (once it moves) is given again
  to its bearer with another spot (`replaces`, `attempt`+1) while the aura has 1.5 s left; a refused stack member's place
  goes to the next nearest member. Where no controller plans the party, the bearer's own carried-area / walk-out choice runs.
- **Data**: `bot_hazard_spell_area.area_yd` (`sql/updates/characters/master/2026_12_14_01_characters_bot_hazard_spell_area_radius.sql`):
  the radius of a scripted area whose spell names none. 1285616 is a single-target spell, so both Raging Crosswinds rows
  planned at the 2 yd minimum; they now carry the script's 8 yd.

## Choosing the boss (survey of the scripts and the stored references)

| boss | spread / stack mechanic in the script | reference damage | verdict |
|---|---|---|---|
| 3420 Sszorak | Raging Crosswinds: ten players (five 1285425, five 1285453) at 49.5 s and every set; at the 8 s expiry 1285616 hits every player within 8 yd of each bearer (`spell_sszorak_raging_crosswinds`) | 1285616: 3.24 M in LAbBQ2Cdt7NfK3Zv#2, ~100 k a hit, 12-16 hits a wave | **chosen**: ten bearers a wave, damage set by placement only |
| 3445 Entombed Sentinels | Unstable Miasma 1288260 on one player every 41 s, Clinging Murk 1288297 within 8 yd at expiry | retail ids differ (Unstable Miasma 1288282, Clinging Murk 1303097): our script's spell cannot be matched one to one | one bearer, ids unmatched |
| 3421 The Twin Fangs | Ravenous Feast strike split among players within 14 yd (a stack), once a set (71 s) | 1290662: 2.10 M, 46 hits | one cast a kill; also consumes Eternal Venom stacks |
| 3455 Vashnik | Dripping Fangs (a tank damage over time); Plague Froth / Wave raid-wide | none placement-bound | none |
| 3429 The Coiled Altar | Dreadful Presence, Spirit Erasure, Coalesced Venom (raid auras) | none placement-bound | none |
| 3492 Ula'tek | Spectral Coils (a soak round its caster: the soak lane) | - | covered by the soak lane |

Reference: `wcl-ref export 3420 --ranked 1 --difficulty raid-finder --store` stored the top execution-ranked raid finder
kill LAbBQ2Cdt7NfK3Zv#2 (138.1 s, no wipe before it, 3 deaths) beside the stored default tCNKL8W2hpzHYmRF#1 (a
damage-ranked kill, not replaced); its `.stage` is the roster. `reference/crosswinds-6kills.{txt,json}`:
`wcl-ref events 3420 --difficulty raid-finder --ability 1285425,1285453,1285616,1312219 --kills 6`. No event of these
abilities carries x/y. Per kill: ten bearers a wave, every bearer hit by its own blast; hits a wave 11.5-20 (median 15.2;
median 3.2 on members that carried no winds), 102.5 k a hit (amount + absorbed), 1.57 M a wave; kills of 138-403 s hold
2-5 waves, so the per-kill total (2.39-9.84 M) follows the kill's length.

## Runs

Stage: `docs/reference/wcl/3420-raid-finder-sszorak-LAbBQ2Cdt7NfK3Zv-2.stage` without its `cleared 3497` line (see
Blockers in the run report: raids staged with it idled at the wing's zone-in), five copies per side in one wave
(`scripts/multi_suffix.py`): each raid of 25 enters finder wing 3318 at once, kills The Lost Explorers and walks to
Sszorak. Slice bots.conf: `Bot.Stage.SkipFinderItemLevel = 1`.

| side | build | stage | Sszorak pulls (encounter ids) |
|---|---|---|---|
| before | bots tip c74d0eae73 | `before.stage` (ca-ce) | 6-9 (the fifth raid stranded on the way: a member 417 yd off with no path, `Group.stuck` nopath) |
| after1 | 63ade61343 (orders; the walk-out rule still took the bearers) | `after1.stage` (da-de) | 15-19 |
| after2 | fd580ec0a3 (the walk-out rule passed over for a placed aura) | `after.stage` (fa-fe) | 25-29 |

Telemetry per pull against LAbBQ2Cdt7NfK3Zv#2: `<side>/encounter-N-ref.{txt,json}`. `analysis.{txt,json}`
(`scripts/analyze.py <bots-events.sqlite> before=6,7,8,9 after1=15,...,19 after2=25,...,29 --ref-events
reference/crosswinds-6kills.json`), `roles.txt` (`scripts/roles.py`), `unit-tests.txt` (`tests/game/BotSpreadOrders.cpp`,
`[botspread]`, plus `[botposition]`, `[botsoak]`, `[botorder]`), `setup.check` (the migration's `updates` row and the 8 yd rows).

## Results (medians over the side's pulls; ratio to the reference, band 0.75-1.33)

| metric | reference | before | after1 | after2 |
|---|---|---|---|---|
| 1285616 hits a wave | 15.2 | 30.2 (1.98) | 26.5 (1.74) | 15.0 (0.98) |
| hits a wave on members without the winds | 3.2 | 5.5 | 4.5 | 5.0 |
| 1285616 a hit | 102.5 k | 111.0 k (1.08) | 110.7 k | 111.0 k (1.08) |
| 1285616 a wave (per event) | 1.57 M | 3.18 M (2.02) | 2.85 M (1.81) | 1.66 M (1.05); pulls' waves 0.70-1.54 |
| 1285616 a kill, against the retail kills with the same 2 waves (2.59 M) | 2.59 M | 6.36 M (2.46) | 5.70 M (2.20) | 3.31 M (1.28); pulls 1.03-1.54 |
| avoidable (Ravage 1277101 + Mutilate 1285999) | 99.8 k/s | 26.9 k/s | 22.9 k/s | 24.7 k/s |
| kill time (spread) | 138.1 s | 201.8 s (194.7-206.6) | 196.9 s (186.0-199.9) | 195.8 s (192.7-202.9) |
| deaths / kills | 3 / - | 0 / 4 of 4 | 0 / 5 of 5 | 0 / 5 of 5 |

The kills last about 196-206 s: two Raging Crosswinds waves land (57.5 s, 116 s) and the third set's winds (199.5 s)
are still on the bearers when Sszorak dies. Against the six retail kills' per-kill median (6.20 M, kills of 264 s median
and 3-4 waves) every side reads 0.53-1.03; the per-wave figure and the per-kill figure of the 2-wave retail kills compare
like with like.

Orders (after2): 115 spread orders, every one acknowledged (115 accepted; 7 later refused{range} by the executor while
walking, 5 of them given again to their bearer with another spot and landed or missed, 2 not, the aura ending within
1.5 s); every order closed: landed 94, missed{range} 4, refused{range} 7, cancelled{window_closed} 10 (the third wave's
winds when Sszorak died); none left open. No stack order: no Venomous Abyss aura row lands a shared area.
after1: 110 orders, 5 landed, 95 missed{range} (9-38 yd from the spot at the landing): the encounter's walk-out rule on
1285425/1285453 (UpdateEncounterWalkOut, rank 8) took the bearers before the carried-area layer, fixed in fd580ec0a3.

Seconds off target: the walk from issue to arrival is 2.5 s per order (median; max 6.4 s); the bearer then holds its
spot until the landing, 8.5 s after the issue. A ranged bearer keeps casting at its spot (every spot is within 38 yd of
Sszorak); a melee bearer is off the boss for the whole 8.5 s. Kill time did not get slower (201.8 -> 195.8 s).

Movement.owner.refused (the pulls' players): only walk_out (rank 8) over assist (rank 3) at start_attack - the per-bot walk-out layer
(Sszorak's other walk_out rules, Venomous Surge 1305963), as before (before 67-126 a pull; after2 46 and 50 in two pulls); no refusal of a
higher-ranked asker.

Per role (k/s, median; ratio to LAbBQ2Cdt7NfK3Zv#2), before -> after2: tank damage 117.7 (0.77) -> 123.2 (0.80), healing
55.7 -> 54.2, taken 88.9 -> 89.1; healer damage 135.2 -> 134.5, healing 168.2 (0.30) -> 141.2 (0.25), taken 36.7 -> 28.7;
damage dealers' damage 1879.2 (0.65) -> 1944.6 (0.68), healing 35.3 -> 27.5, taken 134.2 (0.28) -> 107.7 (0.23).
Every side is out of the kill-time band (138.1-172.7 s) on raid damage done (0.65-0.68 of the reference for the damage
dealers), as before this change.
