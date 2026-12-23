# The Hoardmonger at +24: why members die

Data: the eight keys of `docs/evidence/i1903nb` (eleven pulls, six of them at +24 by the parties ba, bb and bc) and eight logged +24/+25 kills. No new party was run: every
"after" below is a replay or a calculation over the recorded pulls, not a new key.

## Numbers

Hits, ticks, throws per set and maximum health agree with the logs (`tables/rates.txt`, `waves.txt`, `bellow.txt`). No spell value and no script line was changed.
Toxic Spores cost 24.5-66 k/s here and 31-60 k/s in the logs. Mushrooms are not touched too often (`tables/touches.txt`; ours counts new applications only, the
logs also count added stacks, so the rates are not comparable one to one, the times and roles are). Ours touch more of them within 4 s of the
throws (26 % against 7 %); in the log with the same classes the tank takes 26 % of the touches, ours 40 %.
Feint lowers the bellow (0.79 to 0.43 of the unreduced hit in the logs) and hardly the throws (0.80 to 0.69) (`tables/defensives.txt`).
`tables/dispels.txt` lists only the healer's own dispel spell: the logged Restoration Shamans' dispels come from other spells.

## The 27 deaths (`tables/chains.txt`)

- The bellow's strike was forecast at 22 % of maximum health, its direct hit is 83 %, 75 % landed (`tables/strike.txt`; median error 53 points, 6 with the direct hit).
  A member at 63-76 % was not healed ahead of it.
- The healer's choice gave the tank 50 and itself 30 points over a damage dealer. Fitted on casts: ours +21 and +26 points, the logs +3 and +4
  (`tables/heal_choice.txt`, `heal_choice_run.txt`). Members at 10-30 % die to the ticks while the healer heals itself or the tank.
- ba, first pull: the wipe closed at 89.3 s with one member dead, because two deaths of members already raised counted. The four deaths after it follow from the stand-down.
- Two or three throws on one member within 4.4 s. 27 of the Subtlety Rogue's landed orders for them were Feint, 3 Cloak of Shadows.

## Replay (`tables/replay_bellow.txt`)

The recorded damage and heals, with the healer's own targeted heals given to the member the corrected choice names: 14 deaths in 26 bellow windows become 10 at +24
(2 become 1 at +20). The lowest living member at the strike has a median of 90 % before and 86 % after: the gain is in the ticks, not in the health at the strike.
Four of the ten deaths, all of the Holy Paladin, are of a member that did not die in the recorded walk of that window. The weights were compared on these same windows (10 to 14 deaths for the small role weights,
20 for the former 50 and 30 with the corrected strike), so the replay is not an independent test of them. It leaves out changed casts, defensives and movement.

## Readers

`logs.py` and `ours.py` cut the data; every other reader names its arguments in its first line.
