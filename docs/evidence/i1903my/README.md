# Missing damage of Subtlety, Arms and Elemental at the bosses of Den of Nalorakk

Before: the i1903mj archive (build 4e9c0cc22f7, three +20 keys and one +24 key). Reference: Warcraft Logs
nMqTCFLx9XH31vG6#14 (+24). No key was played for this set; the correction has not been measured at a boss.

## The gap in k/s (`tables/parts.txt`, by `readers/parts.py`)

"Carried creatures" is the reference's damage to creatures brought into the boss, less ours. "Idle" is the idle time above the
reference's at our boss rate. The remainder is damage per busy second. The three are a bookkeeping split, not measured causes.

| boss, specialization, key | gap | carried creatures | idle above the reference | damage per busy second |
|---|---|---|---|---|
| The Hoardmonger Subtlety +20 / +24 | 201 / 163 | 113 / 113 | 12 / -7 | 76 / 57 |
| The Hoardmonger Arms | 146 / 138 | 157 / 157 | 16 / 6 | -27 / -25 |
| The Hoardmonger Elemental | 103 / 94 | 105 / 105 | 12 / 3 | -14 / -14 |
| Sentinel of Winter Subtlety | 261 / 231 | 180 / 168 | 32 / 17 | 49 / 46 |
| Sentinel of Winter Arms | 140 / 93 | 150 / 133 | 6 / 1 | -16 / -41 |
| Sentinel of Winter Elemental | 152 / 139 | 145 / 114 | 26 / 28 | -19 / -3 |
| Nalorakk Subtlety +20 | 188 | 100 | 70 | 18 |
| Nalorakk Arms +20 | 209 | 156 | 44 | 9 |
| Nalorakk Elemental +20 | 157 | 115 | 22 | 20 |

Shadow Blades, Avatar, Ascendance and Stormkeeper are cast inside the bosses about as often per minute as in the reference. The reference's potions were not counted; ours use none or one per boss.

## Corrected: a rule's `target_*` gates read the tank

`RunDslRotation` matches each rule once before its target is resolved. That early match read the target the rule before it had
left. A `group_tank` rule resolves its target even when its guard does not hold, so the Tricks of the Trade rule of
`native/261_subtlety.dsl` left the tank there and Backstab's `target_distance <= 8` was the distance to the tank. At a lone boss
Backstab is the only builder outside Shadow Dance: more than 8 yd from the tank the rogue swung at the boss with full energy and
cast nothing, and no row said so. `Program::EarlyMatch` now reads the victim.

* `tables/tank-distance.txt`: in the gaps the rogue is more than 9 yd (centre to centre) from the tank in 99 % of 857 samples,
  median 15.8; at its Backstab casts the median is 10.1.
* `tables/estimate.txt`: gaps of 7 to 35 % of a boss. ESTIMATE, if they ran at the rogue's rate outside them: The Hoardmonger
  +9 to +28 k/s, Sentinel of Winter +36 to +46, Nalorakk +21 to +51. It is an upper figure: damage bound to cooldowns does not grow.
* `tables/pair-check.txt`: corrected build, one dummy, the tank standing 20 yd away: 144 casts in 143 s, 53 Backstabs, longest gap
  2.0 s. The build without the correction was not run in this arrangement.
* `tables/unit-cases.txt`: the `[BotRotationDsl]` cases; one asserts that the earlier reading gives the wrong answer.

Any rotation where a rule with a `target_*` gate follows a `group_tank` rule could be affected (Outlaw, the mages, the warlocks and
the healers have `group_tank` rules). They were not checked one by one.

## An unintended dungeon run

`party1.txt` and `party2.txt` come from a party of five staged in the instance for a dummy check. With a tank in it the party began
to play the dungeon by itself: keystone, 5 pulls and 21 kills from 16:23:56 to 16:25:53 PST, deleted at 16:27. Nothing above rests on it.
