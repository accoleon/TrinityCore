# i1903ij: the carry of route pulls 13 and 14 to The Hoardmonger

Base slice/i1903if 0e051e99c0d. Wave 1 on 7523d9758fa, wave 2 on 067f66f9078. `Bot.Dungeon.GatherLearn = 0`, carry on.

## Recorded carries (before)

63 carry gathers of keystone parties (`tables/carries-recorded.txt`); 3 are not readable (bots deleted and staged again under one name).
The window ends with the gather. "Turned": a carried creature off the tank and at least 40 % of a health bar of hits on the members.

| | read | held, boss not pulled | turned | death | wipe | boss pulled with the pack | still running at the end |
|---|---|---|---|---|---|---|---|
| +20 | 28 | 13 | 8 | 3 | 2 | 1 | 1 |
| +24 | 32 | 10 | 8 | 10 | 3 | 1 | 0 |

A further 91 gathers are from staged or earlier runs in which the boss could already be pulled; most were delivered in 7 to 21 s.

Cause, from the first melee hit of each carried creature on a member (`tables/first-struck-recorded.txt`, 54 creatures): the tank had no
spell damage on it in 33; the member was 36 yd from the tank at the median (39 of 54 over 20 yd); 47 of 54 fell in the walk; the healer was
struck in 29. Melee swings carry no target guid in the archive and are not counted as the tank's damage.
The code path: one taunt drew a pack, the leg closed as soon as the pack fought, `SecureDrawn` looked 10 yd round the tank only, the walk went on
to the boss's front, the members held their damage beyond 30 yd from the boss, and the boss was still immune there (its gate short):
the 22 s wait ran out in nearly every keystone carry (`boss_pull_failed`).

## References (`tables/references.txt`)

All seven (+19 to +25) bring living creatures of pulls 13 and 14 into the boss's pull. First contact 14.5 to 66 s before it (median 35 s).
+24 (26582959): boss at 270 s, first contact 35 s before, 8 creatures alive at the pull, dead 7 to 79 s into the fight. The tank taunts,
then Keg Smash 8 times and Breath of Fire 5 times, stands about 50 yd short of the boss from -26 to -11 s with the pack at 2 to 6 yd, then walks with it
10 to 17 yd behind. The dealers strike the pack throughout; the healer places five offerings meanwhile and heals little (1.1M on the tank).

## Changes

- The carry is fought at a stand 45 yd of walk before the boss (`CarryStand`, `BotCarryRules::PointBefore`), as an ordinary gather: dealers strike it.
- A leg closes when the tank has struck every creature of it, or after 4 s (`StrikesOn`).
- `SecureDrawn` looks 30 yd round the tank on a carry.
- Nothing drawn: `NothingDrawn` ends the carry, the route pulls are ordinary ones.
- The boss is brought beside the pack by the overlap lane once it can be pulled; a carried pull under way no longer blocks it (`Fought`).
- The pack's load together with the boss is asked at the boss, not before the gather. In wave 1 all four +24 parties were refused
  (`too_heavy`; load share 0.53 in `bc`, 0.58 in `bd`) and gathered 71 to 177 s later, after one of the packs had been woken.

## Waves (after)

Wave 1: four +20, four +24. Wave 2: eight +20, four +24: four suffixes meant for +24 were staged at +20 by the driver and kept.
22 carries; 2 further gathers ended at once for a pack in the way (`tables/carries-new.txt`).

| | carries | held to the stand | turned | death | party wipe that followed |
|---|---|---|---|---|---|
| +20 | 13 | 5 | 7 | 1 | 1 |
| +24 | 9 | 4 | 4 | 1 | 1 |

11 creatures struck a member first in 22 carries (54 in 60 before); deaths before the gather's end in 2 of 22 (18 of 60 before).
The share of turned carries did not fall. The boss was pulled beside the living pack in 2 carries (`ce` 5 creatures, `bf` 4); in 14 readings the
overlap lane refused it because the healer was not ready.
`nothing_drawn` did not occur in either wave: that branch has not run.

Seconds from the last death of route pull 12 to the boss's pull (`tables/pull12-to-boss-*.jsonl`; first pull of a party):

| | parties | median | range | parties with a death | wipes | first fight a kill |
|---|---|---|---|---|---|---|
| +20 recorded, carry | 26 | 392 | 255-622 | 7 | 4 | 25 |
| +20 recorded, no carry | 8 | 398.5 | 285-423 | 2 | 0 | 7 |
| +20 new | 12 | 306.5 | 161-456 | 2 | 1 | 12 |
| +24 recorded, carry | 16 | 516.5 | 356-746 | 7 | 0 | 0 |
| +24 recorded, no carry | 21 | 390 | 246-606 | 4 | 0 | 9 |
| +24 new, wave 1 (`bc`) | 1 | 563 | | 1 | 0 | 1 |
| +24 new, wave 2 | 3 | 573 | 488-698 | 2 | 1 | 0 |

`gz` (reduced map) is left out. `bg` (+24) has no readable end of pull 12; its first fight was a wipe. `ba` and `bb` were in the boss fight when
wave 1 was ended by the restart; `bd` had not pulled him. The recorded parties ran on other builds: there is no carry-off party on this build.

First deaths in the new carries: `ce` Outlaw 562 s, `bf` Feral 984 s, `ca` Restoration 553 s (at the stand); the Earthwhisper Tender killed all three.
It casts from where it stands: 62 to 86 yd from the tank when the stand began in `ce` and `bf`, near the gate's Barrel of Apples a member walks to. Its leg
closed on the 4 s bound or before. That is the part of the cause that is left.

## Recommendation

Carry off at +24. Off at +20 too for now: about 90 s sooner at the median, but one wipe in 12, and no carry-off party on the same build to compare with.
No default is changed.
