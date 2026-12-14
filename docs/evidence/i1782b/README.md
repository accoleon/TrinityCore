# item 1782: the planners take the pull plan's assignees; The Lost Explorers pull timeline

Slice `i1782b`: `hold/i1782a` (pull plan, 3 commits) rebased onto the bots tip a34851b230, then:

| commit | change |
|---|---|
| e7e71dd876 | group cooldown (sequence plan and reactive), external, kick and soak planners take the plan entry's member first; soak entries assigned ahead from where the raid stands (the soak planner's own choice on that projection), final 2.5 s before the cast; a walk-out entry names the cast's target as the cast begins; a cast seen late or early moves its caster's later entries of it (kept by a re-plan); The Lost Explorers declare their pull timeline (`boss_lost_explorer::GetPullTimeline`, timers in `LostExplorersTimers`) |
| d3f22d139a | a kick entry is assigned the kicker that reaches the caster ahead of the cast (its planned kicker while that one does), final 1.5 s before; a planned group cooldown or external spent off the plan re-plans (`spent:<bot>:<kind>`) |
| 07fa5da1b5 | a re-plan after a raid cooldown cast began still plans the window it opens later (the Ritual of Awakening window was dropped by a re-plan inside the Ritual's first 28 s) |
| 1abbd5417a | a member's death re-plans from the bot's death edge (`BotAI` -> `BotPullPlanOrders::NoteDeath`), also when a battle resurrection comes before the plan's next 250 ms tick |

Staging: `docs/reference/wcl/3470-raid-finder-nekzali.stage` (`finder 3316`) and
`docs/reference/wcl/3497-raid-finder-lost-explorers.stage` (`finder 3318`), each from its wing entrance, five copies of each
per wave (`./stack.sh stage i1782b <file> --suffix X`), ten raids at once; the previous wave parked (`park-*.stage`).

| set | build | Nek'zali raids / encounters | Lost Explorers raids / encounters |
|---|---|---|---|
| `before/` | bots tip a34851b230 | p-t / 1-5 | p,q,k,s,t / 6-10 |
| `after1/` | e7e71dd876 | u-y / 13-17 | u-y / 18-22 |
| `after2/` | d3f22d139a | a-e / 30-34 | a-e / 35-39 |
| `after3/` | 07fa5da1b5 | f-j / 45-49 | f-j / 50-54 |
| `after4/` | 1abbd5417a | - | l,m,n,o,z / 63-67 |

Files per set: `encounter-N-ref.txt/.json` (`telemetry i1782b encounter N --ref`), `plan-share-<encounter>.txt/.json`
(`scripts/plan_share.py`: plan versions and reasons, planned share per order kind, orders given to the entry's own member
per kind and the class of the others), `bars.txt/.json` (`scripts/bars.py`: every Icebound Flames bar and how it ended),
`kicks.txt/.json` (`scripts/kicks.py`, the i1748j script). `unit-tests.txt`: `[botpullplan]` and the whole tests binary.

## Results

Kill times (s) and deaths:

| set | Nek'zali (ref 156.1, x1.25 = 195.1) | deaths | Lost Explorers (ref 90.4) | deaths |
|---|---|---|---|---|
| before | 142.6 142.1 142.8 139.3 145.6 (median 142.6) | 0 | 174.2 160.0 157.6 163.7 164.0 (median 163.7) | 2 (Throw Junk) |
| after1 | 142.9 153.8 146.1 144.3 152.0 (median 146.1) | 0 | 165.7 166.3 178.8 188.7 228.5 (median 178.8) | 0 |
| after2 | 150.2 140.9 145.8 140.1 151.8 (median 145.8) | 0 | 156.5 160.0 172.5 164.9 181.0 (median 164.9) | 0 |
| after3 | 147.9 140.0 141.9 140.3 143.6 (median 141.9) | 0 | 166.5 159.1 158.4 169.3 156.7 (median 159.1) | 1 (Throw Junk, battle-resurrected after 9 ms) |
| after4 | - | - | 169.9 164.9 156.6 162.2 156.1 (median 162.2) | 1 (Throw Junk) |

Every Nek'zali kill is under 195.1 s (all of them, before too, are faster than the reference's 156.1 s: the telemetry
band reads that as "faster than the reference"). Every Lost Explorers kill is far over the 113 s band, before as after
(i1748j: 163-191 s); after1 pull 22 (228.5 s) is that raid's own damage (its Unholy Death Knight 66 % active).

Orders given to the plan entry's own member (`plan_same_bot`), pooled per set (of the orders linked to an entry):

| set | group cooldown | external | soak | walk-out | kick |
|---|---|---|---|---|---|
| i1782a after-2 (Nek'zali) | 0 % | 0 % | 0 % (no member assigned) | 0 % (no member assigned) | - |
| after1 Nek'zali | 15/15 | 5/8 | 124/124 | 5/5 | - |
| after2 Nek'zali | 14/14 | 1/1 | 119/120 (1 busy) | 5/5 | - |
| after3 Nek'zali | 14/14 | 3/5 | 124/126 (2 busy) | 5/5 | - |
| after1 Lost Explorers | 12/12 | 25/29 (2 none) | - | - | 9/18 |
| after2 Lost Explorers | 12/12 | 20/21 | - | - | 16/19 (1 refused) |
| after3 Lost Explorers | 13/19 (1 busy) | 20/25 (3 none) | - | - | 20/21 |
| after4 Lost Explorers | 10/15 (1 refused) | 16/19 | - | - | 17/22 (2 refused) |

Nek'zali orders from a plan entry: after1 384/384, after2 395/396, after3 388/389 (the one unplanned in after2 is the
Ritual of Awakening window a re-plan dropped: fixed in 07fa5da1b5, after3's one unplanned is a stand).

Icebound Flames (Scrollsage Iku, interruptible), `bars.txt`:

| set | bars | interrupted | ended by Iku (Mor'zahi's Command) | ended by the kill | completed | doubled | kick orders to the planned kicker |
|---|---|---|---|---|---|---|---|
| before | 19 | 18 | 0 | 1 | 0 | 0 | - (no plan) |
| after1 | 18 | 15 | 1 | 1 | 1 | 0 | 9/18 |
| after2 | 17 | 13 | 3 | 1 | 0 | 0 | 16/19 |
| after3 | 22 | 19 | 2 | 1 | 0 | 0 | 20/21 |
| after4 | 20 | 17 | 2 | 1 | 0 | 0 | 17/22 |

i1748j: 26 bars, 25 interrupted (the other ended by Iku), doubled 0, wasted 0. The after1 completed bar is the pull
cast of encounter 20: its kick order (Farvlarx, Counterspell) was refused `cooldown` 3.8 s into the 4 s bar, too late
for a second kicker (before d3f22d139a's reach assignment). No wasted ordered kick in any set (`kicks.txt`).

## The re-plan after a death

after3 encounter 51 (Seiglukreixf, Throw Junk at 123.0 s) did not re-plan: Kuhounf's battle resurrection was accepted 2 ms
after the death and the bot was alive 9 ms after it, inside one 250 ms plan tick, so the tick's dead scan never saw it
(`bots-events-after3.sqlite`: `Combat.death.died` 123042, `revived` 123051 `dead_ms 9`; plan versions 1-6 are pull,
refusal, spent, refusal, spent, spent). 1abbd5417a reports the death from the bot's death edge.

after4 encounter 66 (instance 45): `Combat.death.died` Seiglukreixz at 119.068 s (Trader Gebbo), `Group.controller.plan`
v4 `death:Seiglukreixz` at 119.189 s, revived by Kounucharnz's battle resurrection at 121.596 s. Entries naming the member:
v3 one stand (105.8 s), v4 none, v5 (`spent:Saeglukz:external`, 122.2 s, the member alive again) one stand at 122.2 s.
Orders to the member between death and revive: none (its target order of v1 closed `landed` at 119.140 s; the next is
v4's target order at 121.657 s, after the revive).

## Not met / open

- Lost Explorers kill times stay 156-229 s against the 90.4 s reference (113 s band), as on the bots tip (157-174 s) and
  i1748j (163-191 s): the raid finder groups' damage, not the plan.
- Lost Explorers group cooldown orders from the plan entry's member: 10/15 to 13/19 in after3/after4: Bortral
  (Preservation Evoker) planned for a window while Rewind is on cooldown (`refusal:Bortral*:group_cooldown:cooldown`
  re-plans at 74 s and 106 s in every pull), and windows of Mighty Thud 1296095 / Explosive Surprise 1297625 (the
  empowered kit) that the pull timeline does not declare, ordered unplanned.
- Kick orders to the planned kicker 17/22 in after4: three orders at 110 s and 145 s went to the Guardian Druid while the
  entry named the Protection Paladin (`plan-share-3497.txt` "unexplained"), not traced further.
