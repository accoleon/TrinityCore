# i1903ic: which bellow of The Hoardmonger gets a raid cooldown (item 1903)

slice/i1903hv with i1903hp and i1903hy merged. The Hoardmonger at +24, first pulls. Bellow = Ravenous Bellow 1234681 or Hearty Bellow 1235125.

## Result

| | i1903hy wave 1 | i1903hy wave 2 | this wave |
|---|---|---|---|
| completed first pulls, kills | 8, 8 | 8, 5 | **7, 6** (241 to 269 s) |
| bellow 6 with a raid cooldown | 5 of 8 | 5 of 8 | 6 of 7 |
| raid cooldowns spent at no bellow | 3 | 4 | 1 (a dying member) |
| bellow 6 with a death within 9 s | 2 of 8 | 4 of 8 | 2 of 7 |

`tables/wave1.txt`, `tables/wave-before-hy3.txt`, `wave-before-hy4.txt`. The raid cooldowns go where the rule sends them. **The kills do not show an improvement**: 6 of 7 lies between the two waves before.

**One pull is void.** ih engaged 165 s after the others and the logout of the wave cut it off at 180 s with the boss at 34 percent; `wave1.txt` lists it as a wipe and counts 8 pulls, the
table above leaves it out. **One wave was run, not two**: the check left no code change to test (see "Tried"), and an unchanged build is not run twice.

## Why the later bellows kill

121 pulls, members but the tank, medians (`tables/per-bellow.txt`, `healing.txt`):
- The hit is the same at every bellow (0.55 to 0.69 of maximum health), and so is the health going in (about full).
- Bellows 1, 4 and 7 are softened: the healer's Soulcoiler Ritual Vessel barrier and the two minute own defensives (Astral Shift, Die by the Sword) are back for them.
- At bellow 6 neither is back, lasting damage is already running (0.03 of maximum health a second, 0 before it), and the healer is near 10 percent mana.

A death within 9 s, with / without a raid cooldown: bellow 2 1/97, 4/16; 3 4/92, 7/16; 4 0/20, 5/73; 5 3/66, 4/18; **6 8/36, 28/40**; 7 1/4, 12/36. An association.

The reference (`tables/reference.txt`; +24): Healing Tide Totem and Rallying Cry at 2, Spirit Link Totem at 4, Healing Tide Totem at 6; 3 and 5 on own defensives alone.

## Why bellow 6 had none

1. **The reactive answer spent it.** A member at or under 25 percent with any loss ahead freed every held cooldown, for the planner and for the bots' own rows. The loss counted the slam's cone and throws at others.
2. **The plan gave it to bellow 4.** "Most members have an own defensive" flipped between 2 and 3 of 4 members; then all bellows tied and the earliest won.

**Party run 5** (`tables/party-run-5.txt`): `KeptInReserve` and `DamageLanded` refuse nothing here. Both read `GatherPressure`, which is empty while a boss encounter is in progress, and an accepted order returns
before them. All 32 planned orders of its 10 pulls were cast. In 7 of the 10 a reactive order took a cooldown the plan had for later (6 times Rallying Cry at 98 to 101 s): cause 1.

## The rule

- `PlanSequence`: a window's danger is what it leaves of the projected health after the share the members' own planned defensives take (`UpcomingWindow::Cover`, for `Guarded`), below 0 too. The worst goes first, so a cooldown
  that would miss a worse later window waits. Within a tenth of the fullest health of each other the earlier goes first. The projection starts from the health less the periodic damage already on the members.
- A window left with none has the cooldowns of the ones before it dealt again, so that all of them get one, where such a deal exists.
- `DiesNow`: a held cooldown is spent outside the plan only on a member at or under 25 percent that the periodic damage already on it kills, healing counted, and only when no other is ready (`Cooldown::Held`).
  The own Rallying Cry row of Arms and the own Spirit Link Totem row pass the same gate; no row changed.

The healer's barrier is not in `Cover`: the plan does not know a trinket's effect on the party.

## Replay (`tables/replay.txt`, `replay-diff.txt`; `readers/replay.sh`)

The real `PlanSequence` and `PlanFight` on 84 recorded first pulls, old and new. Bellows with a raid cooldown:

| | 2 | 3 | 4 | 5 | 6 | 7 | held ones spent outside the plan |
|---|---|---|---|---|---|---|---|
| before | 67/84 | 75/84 | 24/84 | 73/84 | 52/80 | 17/68 | 29 |
| after | 69/84 | 77/84 | 17/84 | 72/84 | 71/80 | 30/68 | 6 |

The replay is a model: the old plan in it agrees with the recording on whether a bellow is covered in 407 of 509 cases.

## Tried

- The danger rule without the second deal: bellow 6 gained, but bellows 2 and 3 lost 7 and 9 of 78 pulls. Hence the second deal.
- The step of equal danger from a tenth to a half of the health (`tables/sweep.txt`): a tenth to a third score alike (94 to 98, before 86.5). Not changed.

## Open

- ih: bellow 5 (cover 0.20) lost Spirit Link Totem to the turn at 250 s (cover 0.18), which the fight may not reach. The edge of a step decides it; no step width in the sweep removes this kind of case.
- A covered bellow 6 still kills at times (ib Arms, if Feral). ie's healer died 9 s after it, with Rallying Cry up, to the bleed 1235125 (166k a second).
- The two throws in a row on the Feral and the Barkskin spent on throws at others (i1903hy) are own defensives; this rule does not reach them.

## What the next party run must show

- Bellow 6 with a raid cooldown in most pulls that reach it (run 5: 1 of 6 first pulls), read with `readers/wave.py`.
- `group_deadly` orders during the boss only at a member dying of its periodic damage; no Rallying Cry at about 100 s.
- Bellows 2, 3 and 5 covered as before. Fewer deaths within 9 s of bellow 6; the kills need more pulls than this wave to judge.

## Merge note

- `BotCooldownBoard`: no field added or removed. `Sequence` and `Later` are read by the reactive planner's hold as before; their rows carry the new `PlanRow::Cover`. `UpcomingWindow::Guarded` is gone (`Cover`),
  `GuardedAt` is `CoverAt`. A branch that sets `Guarded` does not compile until it sets `Cover`.
- `BotRotationMgrCooldownOrders.cpp`: `MemberDiesNow`, `PartyHealth.LowPct`, the reactive hold, the window projection. The `cooldown_plan` event has a new field `cover`.
- No rotation row, SQL or `Bot.*` key is new. The generated rotation SQL is that of the merge.

`checks.txt`: offline tests, rotation, teardown, event schema, SQL and boot checks.
