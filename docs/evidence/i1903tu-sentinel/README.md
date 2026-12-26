# Sentinel of Winter's opening and the Raging Squall tornadoes; Nalorakk's carried pack

One wave of fourteen parties on commit **12b270e7581** (base dfbebada099), staged one gather before the boss (`set.stage`): Sentinel of Winter 5 of `blood` at +21 (ua to ue) and 5 of route 24460440 at +20 (uf to uj),
Nalorakk 4 of `blood` at +21 (uk to un). ua to ue went on to Nalorakk; those five fights are listed apart. **Acceptance: fail.** Two later corrections (commit b4c118b4734) were **not played**.

## Check (`tables/check.txt`, `readers/accept.py`)

| | asked | Sentinel, blood | Sentinel, 24460440 | Nalorakk, staged | Nalorakk, ua to ue |
|---|---|---|---|---|---|
| burst with the carried pack at the boss | 10 of 10, 4 of 4 | 5 of 5 | 4 of 5 | **0 of 4** | 2 of 5 |
| first 20 s against the route's own log | 0.7 | 0.63 0.77 0.77 0.84 0.82 | **0.31 0.80 0.25 0.49 0.40** | 0.18 0.21 0.21 0.32 | 0.53 0.60 0.18 0.41 0.47 |
| tornado strikes | 2 in ten fights | 0 | 0 | | |
| median fight, s (log 185, 202, 181) | 195, -, 195 | **200** (190 to 204) | 235 (223 to 244) | **200** (199 to 203) | 208 (four kills, 203 to 212; ue was stopped in the fight) |
| deaths in the fight, wipes | 0 | 0, 0 | **1**, 0 | 0, 0 | 0, 0 |

Before, i1903tf: Sentinel on `blood` 205 s, window without the pack in 5 of 5; Nalorakk 209 s, 0 of 4. i1903tg on 24460440: 218 to 238 s. The median of 24460440 is no better than there.
World update diff, sampled about every 10 s from the seventh minute of the wave on (74 samples): median 1 ms, p95 36, max 139. The first keys' minutes have no sample.

## The tornadoes: ours struck too far out

Eighteen logs, 63 casts (`readers/ext.py`, `passes.py`, `like.py`). A tornado has no events of its own but its strikes, so its place is known only as the spot where a member stood when the cast began.

- **Life**: members keep off the spots for 90 s after the impact and stand on them freely from second 90 on (85 member-seconds within 4 yd from second 90 to 120, no strike). As ours.
- **Way**: both strikes fell 5.0 and 6.1 yd or more from the nearest spot of their own cast, 40 and 8 s after it, so a tornado does wander. As ours (at most 5 yd from its middle, median 1.5). Speed: not readable from the logs.
- **Radius**: on foot five members passed or stood 1.5 to 3.5 yd from a spot, two of them for 1.3 and 2.6 s, and were not struck (`tables/tornado-passes-logs.txt`). Our own tornado tracks laid on the logged spots and members: with
  our 4 yd 9.5 members would have been struck, with 2.5 yd 3.1, seen 2 (`tables/tornado-likelihood.txt`; 4 yd is 10^5 times less likely than 2.5). The best fits have a little more wander and 1 to 2 yd, by a factor of 14,
  which two strikes do not settle. **Changed: 4 to 2.5 yd, the wander kept.** The members' own distance (row of `bot_hazard_creature_reach`) is unchanged.
- **The timer for a player**: no logged member is struck twice within 4 s or at all. Whether the tornadoes share a timer is therefore **open**, and ours keep their own. Our double strikes had another beginning: the strike's push
  (1235641 effect 1) threw the member into the next tornado, and all first strikes in i1903tg came from 3 to 4 yd.
- **Damage**: 1175 K unmitigated at +24 (one hit; the other met Divine Shield), ours 548 to 770 K at +20. Not compared further.
- The member struck in 26976463 ran from Healing Wave to the rim, 6 yd from its own spot, 7.6 s after the impact; in 27677950 the Paladin tank turned the boss past the second cast's spots under Divine Shield.

In the wave: no strike in ten fights; five passes under 4 yd, none under 2.5. Members also choose, among the least bad ways out of a wandering creature, one that touches no other first (`BotHazard::PreferClearWays`, until now only in
the party's circle). How often that decided was not counted.

## The opening

- **Sentinel**: in 18 of 18 logs the tank keeps within 1 to 13 yd of its first place until the first Raging Squall (`tables/opening-logs.txt`). `sentinel-opening.patch` (guide) does that, with 80 percent for i1903tg's 88: she has
  84 to 95 percent as that cast ends and at most 75 when the next one's order begins. The slice's `bots_2_data_bot_encounters.sql` is compiled from it. The pack is within 8 yd of the tank at second 4 to 9; no tornado of the first cast struck.
- **Nalorakk**: in log 22980036 the tank strikes him from 31 yd, steps back to its pack and lets him come; the boss and all five creatures are at it at second 5 (`tables/pack-way-nalorakk-log.txt`). Ours ran on to the guide's spot, 20 yd further, and the casters fell 45 to 51 yd behind.
- **The general rule** (`BotTankAt::Opening`): a `tank_at` spot waits, at most 10 s, until the carried creatures are at the tank. **In the wave it held in two Sentinel fights only (ub and ue, 3.4 and 3.7 s) and ended at the first tick in the other seven with a pack and in all of Nalorakk**, because the pack still ran beside the tank as it struck from
  afar. So what the wave shows at the Sentinel is mostly the guide's line. b4c118b4734 lets it end only once the boss is there too. Not played.

## Why Nalorakk was begun without a pack (`tables/pack-before-nalorakk.txt`)

uk, ul, um and uc fought him alone: the pack had died 4 to 23 s before. In uk, read row by row, it stood gathered at the tank for 50 s at (4958, -4851), on the sill of his door (4955, -4853), and the question for the boss was refused with `boss_door` all that time, since
a door that shuts would part them. The log's tank stands there as well and walks in with the pack. b4c118b4734 counts what follows the puller as inside once the puller has further to walk than the creature lags (`BotCarryRules::InsideByPull`). Not played; ul and um were not read row by row.
uh met the Sentinel alone for another reason: `tank_health`, then `boss_healer` (mana) refused her until the pack was dead.

## Where the seconds are (`tables/bins.txt`, `readers/bins.py`)

- Sentinel, `blood`: on the boss 16.9 M in the first 20 s against 20.0; the pack's other damage 38.8 against 51.7. After that no single place stands out.
- Nalorakk: 13.7 M on him in the first 20 s against 23.5, which is most of the 19 s; then second 120 to 140, 12.0 against 18.9, not traced.
- Sentinel, 24460440: 10.5 against 14.8 in the first 20 s, and behind the log in most later parts. Not traced.

## Deaths (`tables/deaths.txt`; `ready` does not know Forbearance)

| key | s | member | killer | ready |
|---|---|---|---|---|
| uh | 565, second 205 of the fight | Arcane | Raging Squall's impact 1235635, 408 K at 51 percent | Ice Block, Alter Time (a Prismatic Barrier order was refused for its cooldown) |
| ug | 184, before the boss | Demonology | Glacial Revenant 1239871 | Unending Resolve, Dark Pact |
| ug | 206 | Subtlety | Avatar of Determination | Cloak of Shadows, Evasion |
| ug | 289 | Demonology | Territorial Matriarch, melee | Unending Resolve, Dark Pact |
| ug | 366 | Demonology | Frostfang | Unending Resolve, Dark Pact |
| ui | 200, 205 | Demonology | Terra Rumbler, The Winter Squall | Unending Resolve, Dark Pact |
| uf | 715 to 777, after the boss | all five, a wipe at the packs behind her | Stormbound Mystic, Magma Totem, Bonded Beasttamer | see the table |

uh's Arcane: the way out of the impact was chosen at -3.0 s and put off for a 1.9 s cast (`finish_cast`, `source_low_hp`); it left at -1.1 s and Rime Detonation 1263597 rooted it at -0.7 s. The circle nobody stood in and the finished cast both had a part; no change made.

`readers/`: the logs are read from the pickles i1903si left in `/tmp/i1903si` (the paths are arguments, in `boss_health.py` fixed); `run` starts those that need numpy.

## Open

- The timer shared or not, the tornado's speed, its damage by key level.
- Whether b4c118b4734's two rules do what they are for.
- Route 24460440's slower first 20 s with the pack at the boss, and its Warlock's deaths on the ridge.
