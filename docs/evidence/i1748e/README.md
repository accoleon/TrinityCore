# i1748e: planned interrupts at Sentinel of Winter with a gear level that lets the Shivercores cast

Before: bots ff65eb258189 (event run_id 9). After: slice/i1748d 0066d5d186 (code 5dd305bdd1, run_id 8). Same stage, same
gear, same slice bots.conf (Bot.Dungeon.QueueWithoutPlayer=1, DungeonId=3051, PartiesPerDungeon=16,
Bot.Stage.SkipFinderItemLevel=1, Bot.Debug.CombatMetrics=1, Bot.Debug.SpellHits=1).

## Stage

`dungeon-party.stage`: the five bots, specs and talents of `docs/evidence/i1748a/dungeon-party.stage`; every gear line
rewritten by `lower-gear.py` (every bonus list that sets an item level, ItemBonus types 1/34/49/51, dropped; bonus list
13442 appended: scaling config 183, item level 214, rare). Items, enchants, gems, crafted stats are kept. Staged per
roster with `./stack.sh stage i1748d <file> --suffix a..x` (all 35 lines ok); average item level: Guardian 216.4,
Restoration 214.0, Frost 214.0, Beast Mastery 214.0, Arcane 214.8 (party 214.6; the i1748a gear was 275.9-330.7).

Calibration (run 7, rosters a and b): 50.5 s and 44.5 s kills, 6 Winter's Shroud bars (`calibration-pulls.txt`).
The measured sides: 41.8-72.0 s kills, 2-6 Winter's Shroud bars per pull. A lower item level slows the trash
(about 22 minutes of trash before Sentinel of Winter at 214) more than the time budget allowed; 214 is the reference
kill's band (48.7-60.9 s) and both Shattering Frostspikes' Shivercores cast.

## Method

Each side is one boot: the 16 finder parties (rosters a..p) queue at boot into 16 fresh instances; each instance got
`instance setbossstate 0 3 <tank>` after the 16 tanks entered (read back: The Hoardmonger DONE, Sentinel of Winter
NOT_STARTED); the guide then walked each party through the trash to Sentinel of Winter. The high-gear unsuffixed roster
(Vorgufen, Baehelk, Flodim, Brachorhou, Kriadrar) was parked with `bots logout` before both sides.

## Files

- `before-pulls.txt`, `after-pulls.txt` (`shroud2.py`): per pull, Winter's Shroud bars and how each ended
  (interrupted / completed / stopped = the caster died mid-cast), kicks, doubled, orders issued/refused/reassigned/
  missed/expired; `server_begun` is the Fractured Shivercore script's Server.log count (equal to the bars on all 32 pulls).
- `after-trace.txt`, `before-trace.txt` (`shroud2.py --trace`): each bar with its caster's order chain.
- `after-refusals.txt` (`refusals.py`): every refused/missed/expired Winter's Shroud order, its backup, the cast's end.
- `before-encounters.txt`, `after-encounters.txt`: `telemetry i1748d encounter ID --ref --difficulty dungeon-mythic-plus`
  (main fadf3377) per pull.
- `*-pulls-run.txt` (`docs/evidence/i1748d/shroud.py`), `*-pullscope.txt` (`docs/evidence/i1748d/pullscope.py`): the
  whole-run interruptible cast bars of the first measure's definition.
- `*-wasted.txt` (`wasted.py`): every non-interrupted outcome row of the run split into a kick's trailing effect and wasted;
  the run's order state changes.

## Results

| | before (ff65eb258189) | after (5dd305bdd1) |
|---|---|---|
| pulls / kills / deaths | 16 / 16 / 4 | 16 / 16 / 3 |
| kill time mean, median (range) | 56.3, 54.8 s (41.8-67.3) | 57.5, 58.6 s (45.7-72.0) |
| Winter's Shroud bars / interrupted (fraction) | 65 / 37 (0.57) | 51 / 41 (0.80) |
| completed / stopped by the caster's death | 19 / 9 | 4 / 6 |
| kicks / doubled | 37 / 0 | 41 / 0 |
| Winter's Shroud orders issued / refused / reassigned / missed / expired | - | 90 / 12 (range 11, silenced 1) / 9 / 0 / 0 |
| run cast bars begun / interrupted (fraction), pull's party, entry to kill | 624 / 524 (0.84) | 571 / 528 (0.92) |
| outcome rows not interrupted: trailing effect / wasted | 560 / 0 | 519 / 0 |
| run orders fired / landed / missed / expired | - | 609 / 609 / 0 / 0 |

Reference (docs/reference/wcl/3208-dungeon-mythic-plus-sentinel-of-winter): Winter's Shroud 14 begun, 9 interrupted (0.64).
Every death on both sides is Frozen Tempest 1297749 (Sentinel of Winter, not interruptible) at 59-62 s.

## After side: the Winter's Shroud casts that completed

- enc 107 +29.1 s (Kriadraro): accepted the predicted order at +28.08, refused `range` at +32.14 with 871 ms left; no
  backup was issued.
- enc 108 +29.2 s (Kriadrare refused `silenced` at acknowledgement +28.27; backup Vorgufene issued +29.92, refused `range`
  at +30.23 with 2786 ms left); no second backup.
- enc 110 +45.1 s (Kriadrarn): accepted +43.13, refused `range` at +47.30 with 1704 ms left; no backup.
- enc 116 +45.1 s, caster 486: no order. The caster's previous cast was kicked at +32.60 (Flodimf); the controller issued
  orders only for the other Shivercore (487) after that; the hunter's Counter Shot was on cooldown (fired +32.58).

The board records nothing for a need it cannot cover (`PlanKicks` skips it when no kicker is in range or can step in), so
the kicker the planner rejected for the three uncovered casts is not in the data. `KickOrderRefusal` returns `range`
for both "out of range" and "no line of sight" (`EvaluateKicker`); the mages stood 13-20 yd from the boss and their
`party_sight` rows show line of sight toggling at those times (enc 107 +32.71 healer_los 0, enc 110 +44.31 victim_los 0).
