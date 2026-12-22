# i1903hv: The Hoardmonger's first pull at +24, with and without the carry (Den of Nalorakk, map 2825)

Base `slice/i1903hr` (5a9100c65a2). Read: party run 4 (+24, six keys: wb wd wf with the carry, wa wc we without), run 3, the staged +24 pulls
of `i1903he` and `i1903hh`, and the retail +24 `Rq8vjW6TXLaMwYPA#1`.

## Answer

- **No party of run 4 carried the pack into the boss.** wb and wd: the carry ended in `boss_pull_failed` and the pack died in its own fight; wf
  only `woken` creatures, no carry gather. The last creature died 13, 75 and 47 s before the pull; in the parties without the carry 48, 38 and
  49 s (`tables/run4-carry.txt`, `tables/run4-first-use.txt`). The four carry parties of the wave here did the same: 10-22 s.
- **Whether the carry costs the pull is open.** Kills of first pulls, carry against none (Fisher, two-sided):

| pulls | carry | none | p |
|---|---|---|---|
| run 4 | 0 of 3 | 3 of 3 | 0.10 |
| wave of this branch | 0 of 4 | 2 of 4 | 0.43 |
| both | 0 of 7 | 5 of 7 | 0.021 |
| both, with the staged pulls without a pack (he, hh: 12 of 32) as none | 0 of 7 | 17 of 39 | 0.036 |

  Run 4 raised the question, so only the wave is an independent test, and it is too small to decide. **No mechanism was found**: health, mana, raid
  cooldowns, Bloodlust, first cooldown use, damage and the members' state going into bellow 6 overlap (below).
- **What goes with a lost pull in both groups is bellow 6 (about 210 s) without a raid cooldown** (`tables/bellow6-pooled.txt`: runs 4, he, hh, and
  the wave's six; pulls that reach it with at most one dead):

| raid cooldown at bellow 6 | pulls | kills | a death within 9 s | three or more dead |
|---|---|---|---|---|
| yes | 17 | 11 | 3 | 1 |
| no | 27 | 5 | 20 | 8 |

  Fisher two-sided: kills p = 0.003, deaths p = 0.0005. This is an association, not a trial: a dead healer also means no cooldown.
- **One reason it is missing: the reactive order spent Rallying Cry on Bonespike Slam** in 4 of run 4's 6 first pulls (wa, wb, wd, we), in both
  groups. wd's bellow plan at 86.3 s expects Rallying Cry at bellow 6 (`tables/run4-plan.txt`). At 97 s the slam's 4 s cast puts all five in its cone,
  the projection reads five deadly members, `group_deadly` orders Rallying Cry at 98.2 s and the members walk out: the slam (1235129) hits nobody, the
  spikes it plants tick for 40-133k each (`tables/run4-slam-hits.txt`). The cooldown is 180 s: back at about 280 s.
- **The other reason is the bellow plan itself**, and it remains: every bellow has the same weight, so a ready Rallying Cry goes to bellow 3 or 4.

## The five questions

1. **State at the first hit** (`tables/run4-pulls.txt`, `run4-ready.txt`, `run4-cooldowns-before.txt`). Tank at 100% health, healer mana 92-100%,
   five alive, no fight for 13-75 s, in all six. Healing Tide, Spirit Link and Rallying Cry ready in all but wf (Spirit Link 41 s short) and wc
   (Rallying Cry 2 s short). Damage cooldowns recovering: 9, 6, 9 of 10 with the carry, 8, 9, 8 without. Bloodlust not back in five of six (327-476 s
   into the pull). Damage potions mostly used 128-276 s before in both groups. The tank's last
   periodic hit is 5-69 s old. Forces 44, 47, 44% with the carry, 46, 47, 50% without; the offerings were done in every party (`run4-forces.txt`).
2. **During the pull.** No creature was fought beside the boss. Damage in the first 60 s: 737, 774, 688 k/s with, 753, 747, 747 without; boss at 208 s:
   15, 16, 19% with, 22, 17, 24% without, so the carry parties were ahead. First deaths: wb 215 s, wf 211 s (bellow 6, no cooldown), wd 237 s (throws),
   wa 210, wc 237, we 156 s. Bellows at 9, 49, 89, 129, 169, 210, 250, 290 s.
   Going into bellow 6 (`tables/*-into-bellow6.txt`) health, own defensives and Toxic Spores damage overlap; the carry parties lose 3, 3, 4, 2, 1, 0
   there, the others at most one.
3. **The carry delays nothing in the boss fight**: same bellow plan rows, same `cone_stand` rows (4-8 in the first 60 s), no throw stand difference.
4. **Re-pulls** (`tables/run4-after-wipe.txt`, `run4-ready.txt`). 169, 79 (wb), 172, 87 (wd), 78, 76 s (wf) after the wipe, always five alive.
   `BotRecoveryRules.h` `ResumeState` waits for the members, health 90%, healer mana 80% and buffs, never for a cooldown. The two long waits are a dead
   member held at `wait_revival_clear` for 45-49 s. Four of the six lose a member before bellow 6 (wb2, wb3, wd3, wf3). Damage potions: none used again.
   Healing Tide is back by bellow 2 in all six, so a wait for raid cooldowns adds no cover at bellow 6. A wait of 57 s (wb2) or 24 s (wf2) would have
   had Bloodlust ready; worth about 3-4% of the boss's health against 21-32% left at 208 s. No wait rule follows from this.
   Long damage cooldowns used in the 150 s before the first pull: mean 14.4 with the carry, 10.1 without (both sets); used in its first 40 s: 8.9 and 8.4.
5. **The reference** pulls him at 270 s with 9 creatures alive (`readers/reference_pack.py`): they die between 7 and 120 s, the kill is at 237 s.
   Spent in the pack and used again at him: Incarnation -141 / +2 s, Adrenaline Rush -83 / +2, Avatar -106 / +5, Niuzao -105 / +17, Healing Tide
   -81 / +52 and +220 (bellow 6), Spirit Link -104 / +137, Rallying Cry -208 / +50. Bloodlust is at -236 and +410 s: not at him.

## Changes

1. **`group_deadly` leaves out a cone the member can still walk out of** (`BotHealProjectMath::ConeLeaveMs`, `BotTimeline::View::DeadlyStaying`,
   `TimelineDeadlyCount`). A cone counts again once the time left is shorter than the walk (reaction 500 ms, 1 yd past the edge), for a member that
   cannot move, and when some of the spell's damage is not the cone's. A member's own defensives, externals and heals read the projection as before.
2. **Bloodlust: the boss being fought counts as a boss** (`BotLustOrders.cpp`). `Creature::IsDungeonBoss()` reads a template flag nothing sets: `boss`
   was 0 in all 590 `lust_schedule` rows of runs 3 and 4, and the boss's own health counted as a boss fight still ahead. A ready Bloodlust was held
   at the first hit in wd 1, 2, 3 and wb 2, for the boss himself. In the wave `boss` is 1; one ready Bloodlust was cast at the first hit (fg), three
   later ones were held for route pull 16, worth 5.5-6.1 against 3.
3. `tests/game/BotGateRules.cpp` includes the headers `BotAI.h` needs: the tests did not build without a precompiled header.

## Wave (build 7b13f2757ac, eight +24 parties, `../i1903ea/den-key24.stage`, bound 8; `tables/wave-*.txt`)

No stage file starts before route pull 13 and `.bots atboss` kills the trash, so the parties ran from the key's start through their first boss pull.

| | fa | fb | fc | fd | fe | ff | fg | fh |
|---|---|---|---|---|---|---|---|---|
| carry | on | on | on | on | off | off | off | off |
| result, s | wipe 253 | wipe 257 | wipe 327 | wipe 329 | wipe 209 | wipe 327 | kill 272 | kill 280 |
| boss left, % | 25 | 41 | 14 | 13 | 35 | 3 | 0 | 0 |
| last creature died before, s | 16 | 22 | 17 | 10 | 42 | 73 | 88 | 72 |
| first death, s | 217 | 125 | 211 | 212 | 116 | 210 | 212 | 213 |
| Rallying Cry at, s | 131 | 96 | 128 | 34 | 128 | 98 | 209 | 128 |
| ordered by | plan | plan | plan | own row | plan | `group_deadly` | plan | plan |
| raid cooldown at bellow 6 | no | four dead | no | no | wiped before | no | yes | no |

- **The slam rule works**: of the six parties with Rallying Cry ready at the slam one ordered it (ff), against four of five in run 4 (p = 0.08). ff's order
  came 0.4 s before the cast; bellow 3 still ticked on members at 38-68% health, three of them under the floor before healing without the slam's hit
  (`tables/wave-without-slam.txt`).
- **It did not cover bellow 6**: one of the six pulls that reached it with a party. The plan put the saved Rallying Cry on bellow 4 in four parties.
- **Kills 2 of 8** against 15 of 38 for the earlier first pulls (p = 0.69): no gain shown.

## What the next party run must show

- With the plan of `i1903hp`: Rallying Cry or another raid cooldown at bellow 6 in most first pulls, and at most one dead within 9 s of it.
- No `group_deadly` order for Rallying Cry in the 4 s of a Bonespike Slam cast, except on members the bellow's ticks already bring under the floor.
- `lust_schedule` rows with `boss` 1 during The Hoardmonger, and `next_pull` never the boss being fought.
- First pulls with the carry on against off, counted as an independent set: this set cannot tell.

## Named, not changed

- `raid_cooldown` plan (`i1903hp`'s): give bellow 6 and 7 more weight than 3 and 4, so that a raid cooldown with 180 s waits for 210 s.
  Also its reactive answer to an unplanned bellow (wf at 90 s) spends what the plan expects at bellow 6.
- Arms rotation: fd cast Rallying Cry from its own row at 34 s, outside any order (line 148 of the program).
- `Creature::IsDungeonBoss()` is always false here; also read in `BotRotationMgr.cpp` `FightBoss`, `BotRotationMgrTimelineBuild.cpp` `entry.Boss`,
  `BotPullApproachOrders.cpp` `AnchorFight`, `BotAITargetOrders.cpp`, `BotAIHazard.cpp`, `BotAIFacing.cpp`, `BotAIAssist.cpp`,
  `BotDungeonMgrGuideWalk.cpp`, `BotDungeonMgrMoveGate.cpp`. Each changes behaviour when corrected.

## Merge note

Three commits of code and tests, no SQL, no new `Bot.*` key, no guide or rotation row. `git merge-tree` against `hs hu hw hx hy hz`: no conflict; against
`hp`: only the generated rotation SQL, which this branch does not touch (regenerate it). `hp` edits `BotRotationMgrCooldownOrders.cpp`, whose `group_deadly` window
calls the changed `TimelineDeadlyCount`; the two changes work together. The slice conf needs the five `Bot.Dungeon.*` keys the base already reads.

Checks: `checks.txt`. Raw telemetry: `RAW-WINDOWS.md`. `delete*.stage` delete the staged characters.
