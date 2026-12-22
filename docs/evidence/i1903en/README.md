# The party healer's reach in the Den of Nalorakk (map 2825)

Offline set: whole runs of the archives i1903dd, i1903df, i1903dg, i1903dn (111 parties, 66192 combat seconds) beside nine cached
reference runs (+17 to +25; 26582959 = Rq8vjW6TXLaMwYPA#1 is the +24). No party was staged. The branch is 5cf25ff236e +
`slice/i1903ef` + the changes below.

## Ours beside the reference (`readers/t2.py`, `t2.txt`)

Combat seconds; a dead member, or one not yet back within 40 yd after a death, is left out, and so is a healer in that state.

| side | tank yd med/p90 | farthest member med/p90 | farthest >25 yd | farthest >40 | a member <80% that is >40 | casting or on the global cooldown | moving |
|---|---|---|---|---|---|---|---|
| 26582959 (+24) | 10 / 26 | 12 / 28 | 15% | 4.5% | 2.9% | 0.719 | 36% |
| the same, first 400 s | 13 / 29 | 15 / 36 | 20% | 9.3% | 5.9% | 0.762 | 38% |
| 27596246 (+25) | 8 / 21 | 11 / 25 | 10% | 1.7% | 1.0% | 0.780 | 36% |
| i1903df | 15 / 35 | 19 / 37 | 35% | 4.5% | 1.2% | 0.900 | 11% |
| i1903dg | 14 / 35 | 18 / 38 | 37% | 5.3% | 2.0% | 0.888 | 16% |
| i1903dn | 14 / 34 | 18 / 37 | 41% | 5.3% | 2.6% | 0.856 | 17% |
| i1903dd | 17 / 37 | 21 / 40 | 43% | 9.5% | 7.2% | 0.862 | 18% |

- The time our healer casts is not a gap: 0.86 to 0.90 beside 0.72 to 0.78 of the two highest references. `264_restoration.dsl` is unchanged.
- The gap is the stand: near the edge of its 40 yd on trash, and far outside the reference's place in boss fights (`bossref.txt`):

| boss fights | tank yd med | farthest member med/p90 | farthest >40 |
|---|---|---|---|
| 26582959, The Hoardmonger | 8 | 11 / 31 | 1.7% |
| eight references, all bosses | 9 | 14 / 27 | 1.8% |
| ours, The Hoardmonger (2240 s) | 29 | 36 / 54 | 25.7% |

Ours has 44 s of Sentinel of Winter and 75 s of Nalorakk: too few to judge.

## The lost seconds by cause (`lost.txt`)

| state | seconds | share of combat |
|---|---|---|
| a member farther than 40 yd | 4034 | 6.1% |
| the healer revived, not yet within 40 yd of its party | 3124 | 4.7% |
| the healer lies dead (146 deaths) | 1192 | 1.8% |
| idle in reach (one below 80%: 1324) | 7426 | 11.2% |

The 4034 s: healer and member both stand 1640, gather with the healer behind the tank 986, the member chases its enemy 526, the healer
walks to its stand 353, the member escapes a hazard 193, the healer follows 149, the healer escapes a hazard 114, the member walks to an
ordered spot 73. No damage dealer eye line to the healer: 0.2 to 0.5% of the time. Mana: 5 s. In a gather the reference is
itself out of reach more often than ours, so the follow is unchanged.

## The 16 Feasts of Misery deaths (`c62.txt`, `feast.txt`)

None comes from a position order, line of sight or a missing rotation row. In 12 the healer had died earlier and was on its way back; in 4 it lay dead.
Of the 12, 7 had been refused at the Ethereal Pyre before that Feast and would have been in reach in time; 5 were not refused.

## Causes and changes

1. **A revived member waits at the Ethereal Pyre.** `BotTravelMgr::ExecutePlanHop` refused every action in combat. The member is in combat
   although no attacker is logged: in the 2 s before 176 of 188 such entries its own damage or healing ran on (`combat.txt`; that this holds the combat is inferred). 162 hops
   ended after 45 s with that refusal (healer 47). Neither the gossip nor the object's script refuses combat. Now
   `BotDungeonMgr::UpdateCross` allows the object when nothing attacks the bot and no enemy it is in combat with is within 40 yd
   (`BotHealerReach::UseLinkInCombat`).
2. **The stand is moved only for a hurt member.** `UpdateStandSpot` required the tank and members below 90% within 40 yd, so a
   member at 38 yd was no miss until the hit had landed. Now a party healer also moves for an unhurt member beyond 35 yd or out of sight
   (`BotHealerReach::Missed`), not for one that walks for a mechanic or is farther than 60 yd, and not while a member in reach is
   below 50%. No such spot: it stays.
3. **The boss band.** A healer had to stand 32 to 40 yd from a boss (`BOT_COMBAT_BAND_MIN`): 68 of its 114 boss stand moves were
   `inside_band` (`band.txt`). A party healer keeps no inner edge now, in its stand and in its hazard escapes
   (`BotHealerReach::KeepsBand`). Raid healers and damage dealers keep theirs.

## Replay

| decision | before | after |
|---|---|---|
| trash, a member >40 yd (`keepboss.txt`) | 2770 s (4.7%) | 1335 s (2.3%) |
| trash, a member <80% >40 yd | 192 s | 130 s |
| boss fights, a member >40 yd | 439 s (21.4%) | 264 s (12.9%) |
| walking added, trash / boss | | 510 s (0.9%) / 104 s (5.1%) |
| hops refused for combat (`pyre.txt`) | 162 | 0 if no unlogged enemy stood within 40 yd |
| healer time in those refused hops | 47 x 45 s = 2115 s | about 4 s each |

`keep.txt` has the other distances: 35 yd gets most of what 28 yd gets for under half of the walking. The kept distance was chosen from that
table, on the same archives the before and after are read from.

Idle seconds: no replayed figure. The rotation is unchanged; the walking added is the most the stand rule can cost.

## What the replay does not show

- It walks in a straight line: no walls, sight lines, hazards, resting creatures or the shipped pick's other conditions. It ignores the member-passing test.
- The boss rows replay the kept distance only. The band's removal is not replayed, so its effect is unmeasured.
- The enemies' places are not logged. For the 162 hops no hit on the waiting member and no logged hit on a member within 60 yd was
  found (`pyre2.txt`; 68 of them had no hit in the 4 s read, 1 no position).
- `feast.txt` takes a straight 7 yd/s run from the far mouth. That a healer in reach would have saved the victim is not shown.
- Whether a healer nearer a boss takes more damage.

## Numbers for one later party run

`python3 readers/party.py NAME` in a directory with the decompressed archive as `NAME.sqlite`. Before (`party-before.txt`):

| number | df | dg | dn | dd | expected |
|---|---|---|---|---|---|
| trash, farthest member >35 yd | 15.6% | 17.3% | 15.2% | 18.5% | below 10% |
| trash, farthest member >40 yd | 4.5% | 5.3% | 5.3% | 8.0% | below 3.5% |
| boss, tank yd med; farthest >40 | | | | 29; 24.4% | below 20; below 10% |
| `use` hops timed out for combat | 44 | 36 | 1 | 81 | 0 |
| healer stand moves `inside_band` | 0 | 0 | 0 | 68 | 0 |
| casting or on the global cooldown, trash | 0.903 | 0.888 | 0.859 | 0.881 | not below 0.85 |

The expected column is a judgement from the replay and the references, not a result. New stand moves have the reason `reach_margin`.

## Checks

`checks.txt`: SQL check ok, 54 rotation rows verified, 396 offline test cases (7 in `tests/game/BotHealerReach.cpp`), the seven earlier boot
checks pass, 53 failed `Validate()` lines as on `slice/i1903ea`, no new kind of `DBErrors.log` line.
