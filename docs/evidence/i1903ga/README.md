# i1903ga: the Berry Bush's Keen-Eyed Striker comes by itself and is held under crowd control

Offline run on `slice/i1903ea` (22c3b493b8c) and `slice/i1903fu` (7a29ca8abb3). No party ran. **The hold orders have never been issued on a server**: the rules are tested offline, the server parts compile and
boot, and the Striker and one Sap were checked from the console.

## 1. What retail does

Sources: 24 stored Warcraft Logs keystone runs (+2 to +25), a Normal video, the +24 Outlaw video, the method.gg guide, our spawn rows, DB2. Readers: `striker.py`, `uses.py`, `trig.py`, `offerings.py`, `../i1903fu/ref_bush.py`.

| point | finding | how sure |
|---|---|---|
| where the guardian is | one 245752, spawn 11000596, on a perch 25 yd from Berry Bush 11000478 and 22 yd above it, in difficulties 1, 2, 8, 23 and 205. The spawn was in our data already; our script summoned a second one on the use | certain |
| what wakes it | not the use. The emote "An eagle descends down to [Scavenge] nearby berries!" comes 1-3 s after the party wakes at the pyre, 58 yd from the bush. The nearest player is 49-61 yd from the bush at the estimated start | high. **Arrival or proximity cannot be told apart**; the script takes a player within 60 yd |
| its way | a glide of about 8 s, then 0.8 s, then Scavenge 1239394 (3 s, interruptible) | medium: fitted to the time from the end of a Sap or Imprison to the cast |
| Scavenge | once, begun in 21 of 24 runs, also under attack and also after a full Sap or Imprison (at 84-86 s, out of combat). Not cast again after an interrupt | high |
| what a finished Scavenge does | the bush is lost, the party can still collect six | medium: method.gg says it steals the offering; in the one +5 run where it finished with the bush unused nobody used the bush later. +16 is inconclusive |
| afterwards | in combat it fights on. Out of combat: **not known**; ours stays at the bush as a normal creature | - |
| forces | 7, as 241816 (`../i1903d/README.md`). The reference route does not need them | certain |
| Berry Bush 11000480 | no Striker spawn near it, used in none of the 24 runs | medium |
| 4 Barrels of Apples, 2 Salmon Pools | no guardian in our data, the logs or the guides: unchanged | medium |
| +19 to +25 | Sap or Imprison at 19.3-23.3 s, berries at 23.9-27.0 s, no damage on the Striker | certain (`../i1903fu/ref-bush.txt`) |

## 2. The server

- `npc_den_of_nalorakk_berry_striker` (`den_of_nalorakk.cpp`): perch, emote, glide, Scavenge once, then a normal creature with its Razor Dive. A crowd control delays it, an interrupt ends the cast and saves the bush, a finished cast takes the bush.
  The summon on the use is gone. This holds in every difficulty.
- `2026_12_21_23_world_den_of_nalorakk_berry_striker.sql`: the script's name; the SmartAI row that cast Scavenge on aggro goes.
- `2026_12_21_13_characters_den_of_nalorakk_berry_striker.sql`: column `bot_dungeon_gate_stage.guard_entry`: 244941 has guard 245752 and calls nothing, 245750 has neither.

## 3. The party's answer

- `BotHoldRules.h` (pure) and `BotHoldOrders`: hold creature X for N ms, from any asker. Ten abilities: Sap 6770, Imprison 217832, Paralysis 115078, Polymorph 118, Hex 51514, Hibernate 2637, Repentance 20066, Shackle Undead 9484,
  Banish 710, Blind 2094. Creature type, range, cast time, cooldown, duration and need of Stealth come from the spell data; immunity, combat, diminishing returns and damage over time on the creature are asked. Damage dealers before the healer before the puller.
- **Freezing Trap 187650 is not in it**: it needs a place on the ground and the creature to walk in. A party whose only control is the trap has today's fight.
- Who must not break it: `AreaOpenAllowed` refuses area spells of members, the tank and pets that reach the held creature (`Spares`); single targets skip a creature under a control that damage breaks (existing).
- The gate asks by `guard_entry`. The member that holds the guard also uses the spawn. It uses it once the control stands; a control that ends early closes the errand and it is shared out again. With nobody to hold the guard the use is asked of the projection as before: today's fight.
- **The errand leaves at once.** While the route leads and nothing is drawn an errand had a bound of 40 yd of detour. From the pyre to the bush and back is 116 yd, so the holder would have left only with the first gather, and Scavenge
  would have taken the bush in every draw of the model (`effect.txt`). `BotGateRules::DetourBound` gives a spawn whose guard is up the longer bound.

## 4. Effect offline (`effect.py`, `effect.txt`)

| to The Hoardmonger's pull | +20 before | +20 after | +24 before | +24 after |
|---|---|---|---|---|
| Striker taken into a first gather of 4-5 creatures | +0.5 to 2.5 s | 0 | +0.5 to 3.5 s | 0 |
| into a gather of 14-17 | 0 | 0 | 0 | 0 |
| Striker fought alone | 17 s | 0 | 26 s (33 recorded) | 0 |
| deaths the projection adds with it at 13 s | none | none | none | none |

- The projection says the time is won only when the Striker would have been fought alone or in a small gather. **How often that happens on the merged branch is not known**: no party ran on it. Against i1903fu's 622 s at +24 this is
  at most 26-33 s, and near 0 when the first gather is large.
- One death goes away in i1903fu's replay: route pulls 1-6 at 204k healing with the Striker arriving at 30 s (the tank at 114 s). At 13 s it does not occur. Pulls 1-8 fail at +24 with or without it.
- The new risk is a lost bush. In the model the control lands at 8.7 s (90th percentile 9.7) against the end of Scavenge at 11.8 s: about 2 s to spare. The model has flat straight ways and assumed delays; none of them is measured.
  A lost bush costs another spawn: the Yearling at bush 11000480 (7 s of fight at +24) or the Spirit at pool 11000498 (47 s), and the walk.

## 5. Checked

| check | result |
|---|---|
| console, map 2825 mythic, no keystone | the Striker leaves its perch, lands beside the bush, takes the berries; out of combat, one Striker |
| Sap 6770 on it in the air | result 0; 8 s later it still hung at z 97.24 (ground 96.32), not in combat; after the control it went on, landed and scavenged. The time of the end was not measured: the bot was moved out of the instance meanwhile |
| **not checked** | the use (no console command does a creature's spellclick), an Imprison, an interrupted Scavenge, a party without a control, a real player |

The Striker's Sap was cast with `.bots cast`, not by a hold order.

## 6. For one later combined party run

`DB` is the run's telemetry archive, `RUN` its run_id.

| number | expect | command |
|---|---|---|
| hold orders by end | mostly landed | `sqlite3 DB "select type, json_extract(payload,'$.state'), json_extract(payload,'$.reason'), count(*) from event where run_id=RUN and json_extract(payload,'$.kind')='hold' group by 1,2,3"` |
| who can hold, and why not | one row per change of answer | `sqlite3 DB "select json_extract(payload,'$.spell'), json_extract(payload,'$.candidates'), count(*) from event where run_id=RUN and feature='hold' and type='choice' group by 1,2"` |
| controls that ended early | 0 | `sqlite3 DB "select json_extract(payload,'$.early_ms'), json_extract(payload,'$.target_fights') from event where run_id=RUN and feature='hold' and type='ended'"` |
| errands with a hold | one per party | `sqlite3 DB "select json_extract(payload,'$.hold_spell'), count(*) from event where run_id=RUN and feature='gate' and type='errand' and json_extract(payload,'$.spawn')=11000478 group by 1"` |
| bushes lost | 0 | `grep -c 'steals the offering' Server.log` |
| parties that fight 245752 | 0 with a holder | `sqlite3 DB "select count(distinct json_extract(payload,'$.group')) from event where run_id=RUN and feature='pull' and type='engaged' and json_extract(payload,'$.spawn_id')=11000596"` |

No guide change was needed. Merge note: i1903fv changes `FitsCalled` and `MakeTarget`; ids of characters migrations may collide with other branches.
