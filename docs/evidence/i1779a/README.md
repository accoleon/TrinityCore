# Soak orders on the controller's order board: raid finder Nek'zali (3470), Hungering Pyre

The controller's soak lane (`src/server/game/Bots/BotSoakPlanner.{h,cpp}`, world side `BotSoakOrders.{h,cpp}`) chooses,
per soak cast of a `bot_encounter_soak` rule, which members stand in the circle and gives each a `Soak` order on the
instance's order board. `BotAI::UpdateEncounterSoak` executes the order (`BotAI::ExecuteSoakOrder`); the bot's own
soaker choice runs only where no controller plans its party. The cast's target selection (`Spell::_cast`, after the
cast-end checks) reports which players the area hit, and that closes the orders.

## The mechanic (boss script, `boss_the_venomous_abyss.cpp`)

- `npc_venomous_abyss_echo_of_jawae::UpdateAI`: Hungering Pyre (1289855, 7.5 s cast) is cast at the Echo's tank, the top
  of its threat list, 18 s after each Soul Transfer.
- `spell_nekzali_hungering_pyre`: `CountTargets` records every player the area (10 yd round the marked member) selects;
  the effect's damage is scaled by 3 for a 25-player flexible raid (`ScaleForGroupSize`). As it lands, `Ignite` casts
  Slithering Flame (1294933, 20 s of fire damage every second) from the Echo on **every living player the pyre did not
  hit**. So hits + flames = the living raid (25 + 0 on every cast here).
- The split: our per-kill pyre total stays near 3.6-5.5 M whatever the hit count (before 16 hits/cast: 3.97 M median;
  after 13: 4.6 M), so the damage per soaker falls as soakers are added; each member not in the circle takes a whole
  Slithering Flame (about 352 k, 41-48 % of max health) instead.

## The soaker count (planner decision)

Every soaker added turns one Slithering Flame (about 47 % of max health over 20 s) into a share of the split
(about 18 % of max health at 13 hits), so by damage alone the whole raid would stand in. The retail raid finder
kills do not: across the six reference kills a pyre hits 12.5 per cast (median of the 12 casts; 13.0 the median
of the kills' medians) and Slithering Flame takes 12 per volley, about half the living raid each. The planner
therefore plans a circle that forms on a marked member for half the living raid, rounded up
(`BotSoakPlan::Config::MarkedShare` 0.5: 13 of 25), never fewer than 8 while 8 live (a smaller split is a share a
soaker does not survive) and never more than the rule's `soakers` (15) plus the marked member. A circle round its
caster (Gore-Rattle's Spectral Coil, `at_caster`) keeps the rule's count. The marked member is one of the hits; a
tank or a human already in the circle is counted, not ordered; the soakers are the nearest living non-tank members
that reach the circle before it lands (within 30 yd, a healer never further, a damage dealer further when its run in
the time left reaches).

## Orders

`Group.controller.order` rows, `kind=soak`: issued at the cast's start (the marked member `role=marked`, rank 0; the
soakers ranked by distance), acknowledged on the bot's next tick (accepted, or refused dead / stunned / target_gone /
range), fired when the bot stands in the circle, and closed by the cast: landed (hit), missed{range} (not hit),
cancelled{cast_ended} (the cast stopped before it landed, for example the Echo died), expired{no_outcome} (no hit
reported). A refusal or an unanswered order is reassigned (`replaces`, `attempt`+1) to the nearest member whose run in
the time left reaches the circle. One `Group.controller.soak` row per landing: planned, ordered, landed, missed,
unordered hits, hits.

## Runs

Stage: `docs/reference/wcl/3470-raid-finder-nekzali-vNkXcCVTYx2p8BZD-3.stage` (the reference kill's players), five
copies per side in one wave (`scripts/multi_suffix.py`, suffixes ba-be, aa-ae, ca-ce; `before.stage`, `after1.stage`,
`after2.stage`), each a raid of 25 entering finder wing 3316 at once.

| side | build | pulls (encounter ids) |
|---|---|---|
| before | bots tip ac31d43277 | 1-5 |
| after1 | 9ffca8864a (soak orders) | 11-15 |
| after2 | 20854de1a2 (reach re-checked until the soaker stands in the circle; tanks in the circle counted) | 21-25 |

Reference: Warcraft Logs, the six raid finder kills `tools/wcl-ref/wcl-ref events 3470 --difficulty raid-finder
--ability 1289855,1294933 --kills 6` (`reference/pyre-flame-6kills.json`); max health of a reference player = its
stamina in the stored reference .json times our bots' health per stamina (20.18, the median of max_hp / stamina over
our victims). Telemetry per pull against vNkXcCVTYx2p8BZD#3: `<side>/encounter-N-ref.{txt,json}`.

Files: `analysis.txt` / `analysis.json` (`scripts/analyze.py`: per pull and medians, soak orders, landings, movement
owner refusals), `analysis-after1.*` (the after1 side alone with before), `roles.txt` (`scripts/roles.py`), `unit-tests.txt`
(`tests/game/BotSoakOrders.cpp`, `[botsoak]`), `RAW-WINDOWS.md`.

## after1 finding

8 of 9 casts drew 13-14 hits; one (pull 11, cast 96821) drew 10: four soakers ordered from 24-41 yd walked toward the
marked tank and stalled about 20 yd short around a Latent Cultist pool (1288554 at 199,-39.6), held by the soak owner the
whole 7.4 s, and were Missed{range}. The executor then fired an order when it installed the walk and never re-checked.
after2 keeps the order Accepted while the bot walks, refuses it as soon as its run can no longer reach the circle before
the landing, and the planner reassigns it to a member that can.

## Results (`analysis.txt`, `roles.txt`, `soak-hits-check.txt`)

Medians over the side's pulls; ratio = ours / reference (six retail kills), band 0.75-1.33.

| metric | reference | before | ratio | after2 | ratio |
|---|---|---|---|---|---|
| Hungering Pyre hits per cast | 12.5 (13.0 kill medians) | 16 | 1.28 | 13 | 1.04 |
| Slithering Flame targets per volley | 12 | 9 | 0.75 | 12 | 1.00 |
| Hungering Pyre % max health per target | 18.5 | 14.2 | 0.77 | 16.5 | 0.89 |
| Hungering Pyre total per kill | 3.58 M | 3.97 M | 1.11 | 3.69 M | 1.03 |
| Slithering Flame % max health per target | 47.4 | 40.6 | 0.86 | 40.9 | 0.86 |
| Slithering Flame total per kill | 8.46 M | 5.86 M | **0.69** | 7.65 M | 0.90 |
| avoidable damage (1295085, 1288554, 1292899, 1294846) k/s | 71.5 | 32.0 | 0.45 | 29.7 | 0.41 |
| kill time s | 175.1 (vNkXcCVTYx2p8BZD#3: 141.2) | 194.8 | | 198.8 | |
| deaths (all pulls) | | 0 | | 0 | |
| kills | | 5/5 | | 5/5 | |

after2 per cast: 13 or 14 hits on all 10 casts (`Group.controller.soak`: planned 13; 12 ordered where a tank stood in the
circle); 131 soak orders, every one acknowledged (127 accepted, 4 refused{range}), every one closed (127 landed, 4
refused{range} each reassigned and the replacement landed); none missed, none expired, none left open.
after1: 131 orders, 113 landed, 4 missed{range} (the stalled cast above), 13 cancelled{cast_ended} (pull 14's second
pyre: the Echo died during the cast), 1 refused{range}.

The four after2 refusals are all one Demon Hunter (Devourer) refusing at issue from 23-29 yd with 7.4 s left: its
`GetSpeed(MOVE_RUN)` makes the 10 yd + run reach shorter than the planner's 30 yd first-plan rule, so the executor
refuses and the next member takes the soak (`replaces`, attempt 1).

Movement.owner.refused (the pulls' players): only walk_out (rank 8) refusing assist (rank 3) at start_attack, before 416,
after1 427, after2 439; no soak refusal and no refusal of a higher-ranked asker.

Per role (k/s, median; ratio to vNkXcCVTYx2p8BZD#3), before -> after2: tank damage 106.9 (0.85) -> 105.2 (0.83), healing
15.4 -> 16.1, taken 34.5 -> 36.1; healer damage 64.9 (0.69) -> 58.2 (0.62), healing 280.9 (0.89) -> 286.9 (0.91), taken
68.7 -> 68.5; damage dealers' damage 1562.3 (0.81) -> 1546.8 (0.80), healing 59.2 -> 57.4, taken 215.7 (0.81) -> 223.4
(0.84). Kill time 194.8 -> 198.8 s (before's own spread 191.8-206.7 s); every side is out of the reference band
(141.2-176.5 s) on raid damage done (0.77-0.84 of the reference per pull), as before this change.
