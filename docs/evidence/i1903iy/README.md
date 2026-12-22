# i1903iy: Sentinel of Winter, tornadoes, the add past the rim, the second Squall spot (item 1903)

Base: slice/i1903it, party run 8 (`../i1903it/party-run-8/`, run_id 6 of its archive). Parties: `../i1903ea/den-key20.stage` and `den-key24.stage` with
`--suffix`, then `.bots atboss Viadok<suffix> 3208` (Nalorakk: `13 1 3209`) once the keystone runs: `wave.sh`. `GatherLearn = 0`, `GatherMaxCreatures = 10`.

## Pulls

Counted by `readers/counts.py` (`*/counts.txt`). "Pulls" includes the pulls after a wipe.

| run | build | +20 kills / pulls | +24 kills / pulls | tornado touches | Shroud hits | Rime Detonations |
|---|---|---|---|---|---|---|
| party run 8 | fd713739ef55 | 3 / 9 | - | 51 | 161 | 7 |
| wave 1 | 8a8b9e785acc | 6 / 8 | 1 / 7 | 19 | 213 | 14 |
| wave 2 | 8272ad878946 | 8 / 8 | 2 / 5 | 10 | 66 | 13 |

Party run 8 is one +20 run from the entrance; the waves start at the boss with cooldowns ready, so their kill count is not the same measurement.
First pulls only: wave 1 +20 6 of 7 (party sa was never placed: a brazier teleport under way undid `atboss`), +24 1 of 4; wave 2 +20 8 of 8, +24 2 of 4.
Kill times: wave 2 +20 161 to 187 s, no death; +24 318 and 359 s (reference +24 224 s). Each wave ran on a different build and
is one sample per party.

## Causes, by evidence

1. **Script: the tornadoes roamed 25 yd.** `npc_sentinel_raging_squall` used `MoveRandom(25)`. The 9 touches in the 24 Warcraft Logs references hit players 1.3 to
   4.7 yd from a landing spot of that cast, up to 63 s after it landed (`readers/touch.py`); the +24 video shows them milling in place. Now 3 yd,
   an estimate inside the 0 to 4 yd those positions allow. Touches 51 in 1792 s before, 2 in 1379 s at +20 in wave 2.
2. **Bots stood still for a wandering creature**, up to 43 s a member (`readers/waits.py`), in the melee chase and on the walk into the eye. Both go round one that stays about its place.
3. **The dealers never reached the west Shivercore.** The floor is wider in the west than the 29 yd circle of `bot_encounter_arena`. In wave 1 a core
   at 4549.6 -5193.5 (36.4 yd from the centre) drew the dealers out and the arena guard turned them back every 2 s: the Outlaw of td did 1 to 11 thousand
   per 2 s to it for 8 s (`readers/coretime.py`). Its Shrouds then went through in the second Frozen Tempest. Dealers turned back in 92 to 114 s (`*/turnbacks.txt`): 48 to 116 times in the five wave 1
   wipes that ended with a core of the second pair alive (tb twice, td, sg, ta), and also 53 and 71 times in two kills (sd, se); 0 to 18 in every wave 2 pull.
4. **The third Squall landed on the second's tornadoes** because `tank_at` had one spot; there are two now and `BotTankAt::PickClear` picks.
5. **Open: Rime Detonation.** 11 of wave 2's 13 detonations fall in a Frozen Tempest (`S` in `counts.txt`): the eye's order takes all five members and the one-member circle gets nobody.
   The references show 0 in 10 of 12. In party kd it is in the last 8 s of all four deaths of the healer and the dealers. Not corrected.

## Ability table

Hits / damage taken in millions per 63.1 s, median of the wave 2 pulls (all +24 pulls, +20 kills). Full: `wave-2/abilities.txt`, `wave-1/abilities.txt`.

| ability | ref +20 | ours +20 | ref +24 | ours +24 | references, hits |
|---|---|---|---|---|---|
| Glacial Torment tick | 9.9 / 2.80 | 15.4 / 3.74 | 7.9 / 2.90 | 13.5 / 4.96 | 5.3 to 18.2 |
| Raging Squall touch | 0 | 0 | 0 | 0.4 / 0.36 | 0 to 1.3 |
| Winter's Shroud | 6.5 / 2.23 | 0 | 0 | 2.6 / 1.70 | 0 to 6.5 |
| Rimeshatter | 2.1 / 0.51 | 1.4 / 0.36 | 1.4 / 0.45 | 1.1 / 0.40 | 0.9 to 4.2 |
| Rime Detonation | 1.3 / 0.81 | 1.9 / 0.97 | 0 | 0.9 / 0.48 | 0 to 2.2 |
| Frozen Tempest | 35.3 / 4.60 | 34.5 / 3.69 | 38.1 / 6.90 | 37.1 / 6.35 | 31.7 to 43.5 |
| boss melee | 19.4 / 3.24 | 21.6 / 2.28 | 20.9 / 9.67 | 21.3 / 2.45 | 16.6 to 21.4 |

Outside 0.75 to 1.33 of the +24 reference: Glacial Torment (1.7 of its hits and damage; the healer's one dispel leaves the second target to 8 to 10 s and a third to the
full 16 s, `*/healer.txt`), Winter's Shroud, Rime Detonation, boss melee damage. Our hit sizes are read after damage reduction and the logs' before it, so no scaling statement is made.

## Nalorakk, baseline (wave 1, four +20, nothing corrected)

No kill in four first pulls: 378, 238, 288 and 229 s (reference +24 kill 223 s); later pulls 146 s, 65, 62 and 18 s. `wave-1/nalorakk-deaths.txt`, `wave-1/nalorakk-abilities.txt`.
Largest hits in the last 8 s of the 16 non-tank deaths of the first pulls: 1242887 7 (boss and Echo together), 1297793 6, 1243408 2, 1297797 1. First death at 21, 113, 93, 99 s.
Hits per member are the reference's (1242887 4.2 to 4.8 against 5.2 in three pulls, 3.0 in nb); the reference takes 1297793 reduced by 86 %, our deaths take single hits of it of 0.7 to 1.2M, against a median of 0.15M.
Reference table: `../i1903ey/ref-abilities-nalorakk.txt`.

## Checks

| check | result |
|---|---|
| offline tests, new directory `/build/iy-tests-1` | 749765 assertions in 768 cases pass (source of 2a4fa599abdf) |
| boot of 2a4fa599abdf | `Missing name` 0, FATAL 0, ASSERT 0 |
| `bot-state-teardown --ref slice/i1903iy` | 0 failing |
| `bot-event-log-schema --ref slice/i1903iy` | 0 failing, but it reports it compared nothing: BotEventLog absent on one side |
| `wow-sql-migration check` | ok |

## Not read

The healer's mana, group cooldowns beside the references' and the per-cast timing table. Own defensives per pull are listed in `*/healer.txt` without a reference beside them.
