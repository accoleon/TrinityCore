# i1903jd: Sentinel of Winter at +24, damage and mechanics beside the references (item 1903)

Base: slice/i1903iy (db30022df18). Parties `../i1903ea/den-key20.stage`, `den-key24.stage` with `--suffix`, placed by `wave.sh` (`.bots atboss ... 3208`),
`GatherLearn = 0`, `GatherMaxCreatures = 10`. Reference: mplus-ref 26582959 (+24, 224 s). Readers: `readers/all.sh DB RUN DIR`, `readers/summary.py`.

## Result: +24 is faster when it kills, not shown to kill more often

First pull of each party (`summary.txt`). Later pulls after a wipe are in `*/counts.txt` and are not counted here.

| wave | build | what changed against the wave before | +20 kills | +24 kills | +24 kill times (s) |
|---|---|---|---|---|---|
| i1903iy wave 2 | 8272ad878946 | base | 8 of 8 | 2 of 4 | 318, 359 |
| 1 | 1491245d0057 | corrections 1 to 4 | 4 of 4 | 5 of 8 | 254, 265, 268, 268, 273 |
| 2 | b81742ce8211 | correction 5; north wall legs east then west | 4 of 4 | 4 of 8 | 264, 277, 277, 282 |
| 3 | df23a911ec0b | side soaker does not wait at a detour's end; second Squall spot southeast | 4 of 4 | 4 of 7 | 264, 265, 310, 314 |
| 4 | ca11a17b3753 | second Squall spot west | 4 of 4 | 2 of 8 | 253, 344 |
| 5 | c6a3dd53316d | the spots of wave 1 again (final build) | 4 of 4 | 3 of 8 | 260, 272, 314 |

- +24: 18 kills in 39 first pulls over the five waves; the base has 2 in 4, so no change of the kill count is shown. 17 of the 18 kills are faster than both base kills.
- Waves 1 and 5 run the same tank spots and give 5 of 8 and 3 of 8. The spread between waves is as large as that, so these waves do not rank the spots of waves 1, 2, 3 and 5.
  The spots kept are those of wave 1, chosen after four waves by its count; wave 5 did not repeat that count.
- Wave 4 (west) has 41 tornado touches in its +24 first pulls against 8 to 16 in the others; it was dropped for that.
- Wave 3 staged seven +24 parties: the suffix `kk` makes a name with three equal letters, which the core refuses. An earlier start of wave 3 was stopped during staging (its build
  held none of the change meant for it) and gave no pull.

## Damage and time (`readers/phases.py`, thousands per second of the party on boss and Shivercores)

The reference's 224 s holds a trash pack of six pulled with the boss until about 108 s (169M of its 382M); its boss damage is 178.1M, ours 178.4M.

| part of the cycle, from cycle 2 | reference | base kills | kills of waves 1 to 4 (mean per wave) |
|---|---|---|---|
| open, 0 to 25 s | 805 to 853 | 507 to 880 | 689 to 743 |
| Shivercores alive | 1118 to 1634 | 360 to 869 | 736 to 848 |
| after them | 827 to 872 | - | 661 to 886 |
| storm, 50.6 to 63.1 s | 813 to 821 | 116 to 595 | 748 to 840 |

The storm is at the reference. The gap left is the Shivercores (alive 23 to 34 s a cycle against 17 to 20) and the open part, 100 k/s under it.
The same party file at The Hoardmonger +24 (party run 8, `../i1903it`, `readers/dps.py`): 675 to 747 k/s in five kills of 260 to 287 s, reference kill 237.5 s.

## Causes and corrections

1. **A member in the eye struck nothing it could reach.** `UpdateInstanceParty` returns before the assist while a soak order is open. Now `BotAI::StrikeFromHeldSpot` with `BotAssistRules::HeldSpotPick`.
2. **Shivercores 30 yd apart, both 15 yd from the boss,** when the Sentinel came to the wall from the south. `tank_at`: a shorter lead is the next leg (`BotTankAt::PickClear`), and a
   `cast_spots` cast lets the tank go at its begin (`CastDue::SpotsTaken`). Pairs in cycle 2 (`*/place.txt`): 22 to 30 yd apart, still 30 in 4 of 12 (wave 1) and 7 of 14 (wave 5). Not solved: the tank
   walks round its own cast's tornadoes and arrives late.
3. **Nobody took the one-soaker circle in the storm.** The references send one member out 1 to 3 s before the circle ends, for 0 to 4 ticks. `BotSoakPlan::SideStandOf`: the soaker stands at the point of
   the circle nearest the eye, leaves as late as its walk allows, a tank first when that point is outside. Detonations in a storm: base 11 in 2608 s (+20 and +24), waves 1 to 5 10 in 13231 s.
4. **Glacial Torment: the Outlaw's Cloak of Shadows was kept for the storm** while three members carried the aura and one healer cures one per 8 s. `BotDispelPlan::SelfCureFirst`. The Cloak now ends his at 0 to 0.5 s in every
   second cycle. Hits per cycle at +24 13.5 before, 11.9 now, reference 7.9.
5. **A soaker left its circle for a Squall that lands after it,** and a circle inside the eye got nobody because all five held the eye's order. `BotSoakPlan::StrikesPast`; `SideStandOf` covers the inner circle.

## Abilities

Hits / damage taken in millions per 63.1 s. Ours: medians of the first pulls of all five waves, and the mean at +24 because several rows are zero in most pulls.

| ability | ref +20 | ours +20 | ref +24 | ours +24 | ours +24, mean |
|---|---|---|---|---|---|
| Glacial Torment tick | 9.9 / 2.80 | 13.6 / 3.37 | 7.9 / 2.90 | 11.9 / 4.53 | 11.9 / 4.52 |
| Raging Squall impact | 0.0 / 0.00 | 0.0 / 0.00 | 0.0 / 0.00 | 0.0 / 0.00 | 0.1 / 0.12 |
| Raging Squall touch | 0.0 / 0.00 | 0.0 / 0.00 | 0.0 / 0.00 | 0.4 / 0.37 | 0.6 / 0.54 |
| Frostspike impact | 0.0 / 0.00 | 0.0 / 0.00 | 0.3 / 0.46 | 0.0 / 0.00 | 0.0 / 0.04 |
| Winter's Shroud | 6.5 / 2.23 | 0.0 / 0.00 | 0.0 / 0.00 | 5.3 / 2.89 | 5.5 / 3.43 |
| Rimeshatter | 2.1 / 0.51 | 1.6 / 0.39 | 1.4 / 0.45 | 1.6 / 0.48 | 1.6 / 0.49 |
| Rime Detonation | 1.3 / 0.81 | 0.0 / 0.00 | 0.0 / 0.00 | 0.0 / 0.00 | 0.4 / 0.32 |
| Frozen Tempest | 35.3 / 4.60 | 35.0 / 3.73 | 38.1 / 6.90 | 36.6 / 6.44 | 37.3 / 6.45 |
| outside the eye | 0.0 / 0.00 | 0.0 / 0.00 | 0.0 / 0.00 | 0.0 / 0.00 | 0.1 / 0.07 |
| Blizzard's Wrath | 0.0 / 0.00 | 0.0 / 0.00 | 1.1 / 1.17 | 0.0 / 0.00 | 0.0 / 0.04 |
| boss melee | 19.4 / 3.24 | 21.1 / 2.24 | 20.9 / 9.67 | 21.0 / 3.28 | 20.7 / 3.20 |

Cast begins (seconds, wave 1): Glacial Torment 7.0, Raging Squall 13.0, Shattering Frostspike 25.2, Frozen Tempest 50.6, then every 63.1; the references +20, +23, +24, +25 are within 1.4 s of each.

## Healer and cooldowns

- Mana at the end of the +24 kills of wave 1: 22, 42, 27, 46 and 31 % (`wave-1/mana.txt`); the base's pulls ended at 0 to 6 %, the reference stays between 71 and 94 %. Casts a minute, ours in two kills against the reference:
  Riptide 9.1 to 9.7 / 5.9, Chain Heal 5.7 to 7.7 / 8.3, Healing Wave 4.1 to 4.6 / 1.6.
- Reference: Healing Tide 13 s, Rallying Cry 141 s, Fortifying Brew 61 s, Spell Reflection each Torment. Ours: Healing Tide once at 180 s in the kill read, no Fortifying Brew. Not corrected.

## What remains, by first death

Largest source in the last 8 s of the first death, 28 first pulls at +24 with a death: Raging Squall touch 1235641 11, Rime Detonation 3 (all in wave 1), Frozen Tempest 3, Frostspike impact 3, Squall impact 3, Glacial Torment 2,
Blizzard's Wrath 2, outside the eye 1.

1. **Raging Squall touches**: 0.6 hits a cycle at +24 against 0 in the reference; a touch throws the member and takes about its health. The largest cause left; not investigated.
2. **The Shivercores in even cycles** (30 yd apart, one casts Winter's Shroud into the storm): 5.5 Shroud hits a cycle against 0. The references carry the second Squall east and the third west.
3. **Direct impacts of Squall and Frostspike** on members (6 first deaths; the median reference takes none).
4. **The third Torment** still runs 16 s in the cycles without Cloak: the references use Vanish, Shadowmeld or Prowl; our parties have no night elf.

Next party run: Rime Detonations in a storm at or near 0, no member outside the eye for more than 2 ticks, party damage in the storm at 750 k/s or more.

## Checks

| check | result |
|---|---|
| offline tests, new directory `/build/jd-tests-1` | 749807 assertions in 772 cases pass |
| boot of the final build | FATAL 0, ASSERT 0, Missing name 0 |
| `bot-state-teardown --ref slice/i1903jd`, `bot-event-log-schema --ref slice/i1903jd`, migration check | ok |
