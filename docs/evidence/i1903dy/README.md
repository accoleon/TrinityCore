# Feast of Misery 1238687 (Spirit of Hunger 245855): the 5 s spike at The Den of Nalorakk +24

Offline run: no party was staged. The effect of the change in a fight is **not measured**; the replays below are estimates over
logged hits. Ours: archives i1903dd (runs 3, 5), i1903df (2, 3), i1903dn (3), level 24 parties only: 54 parties, 595 Feasts, 1992
member-casts without the tank. Reference: mplus-ref 26582959 (Rq8vjW6TXLaMwYPA#1), 4 Feasts, 16 member-casts; 23 more stored
runs of +16 to +25 for the spell facts. The reference sample at +24 is small. i1903dd and i1903df predate e7b479143e0 (a channel in its
cast time is counted in full by the timeline); i1903dn has it.

## The spell (DB2 and the logs)

1.5 s cast, then a 5 s channel: 5 ticks, 1 s apart, on every player within 60 yd, no line of sight, no reduction by distance or
target count; each tick is the leech 1238725. Every Feast begun in the logs finished: it is neither interrupted nor stopped. It
repeats every ~25.5 s in both. Spreading, line of sight and kicks therefore change nothing. Unmitigated tick at +24: 309,333.
Ours matches per class and defensive (warrior 0.93-0.95 of it, rogue 0.85 / 0.87, shaman 0.77 / 0.79, druid 0.87 / 0.90 ours / reference).

One difference, ours easier: 4.7% / 3.8% of the ticks missed (i1903dd 286 of 6127, i1903df 206 of 5489); the logs have 0 misses of
1,785 (`misses.txt`: hit type 1 is a hit, 10 an absorbed or immune hit).

## The spike, share of maximum health per member-cast, no tank (`spike.txt`, `groups.txt`)

| | ours | reference +24 |
|---|---|---|
| Feast after reductions, median | 0.98 | 1.07 |
| absorbed, mean | 0.02 | 0.18 (Soulcoil Barrier 1307578: 0.13) |
| Feast health lost | 0.96 | 0.73 |
| other sources, mean | 0.03 | 0.18 (Razor Dive 0.13, Rotten Ground 0.04) |
| healed in the window | 0.64 | 0.82 (Leech 0.16 against 0.06, Fueled by Violence 0.09 against 0.01) |
| lowest health, median | 0.42 | 0.55 |
| deaths per member-cast | 6.1% | 0 of 16 |

Overlap with other damage is not the cause: the reference takes more of it. Deaths by state at the first tick: no Insatiable Hunger and
Ancestral Vigor 2.2%, without Ancestral Vigor 9.2%, one stack and none 26.5%; own reduction of 25% or more 1.7%, none 4.6%.
Gathers of 12 and more creatures: 26% (65 member-casts, starting at lower health and with 0.16 from other sources).
Insatiable stacks come from fights that drag on: the fifth Feast and later 29% deaths, the first 3.6%.

## Cause: the answer

1. **The healer's party barrier is missing.** The reference uses the Soulcoiler Ritual Vessel 2.9 and 3.7 s before the first tick
   of 2 of 4 Feasts, on its 120 s cooldown. Ours cast it 43 times in 54 parties, 0.002 per Feast in the 6 s before.
2. **Own defensives land on one Feast together, then none on the next.** A defensive's claim ended 0.7 s after the driver's cast; the
   first tick comes 1 s after it. Cloak of Shadows and Spell Reflection's magic reduction gave no claim at all. 166 second
   defensives on one Feast, 133 of them Evasion right after Cloak of Shadows.
3. **Spell Reflection runs on its cooldown.** The reference presses it 0.5 to 2.3 s before all 4 Feasts; ours covers 2 to 3%.
4. Defensives are spent elsewhere: in i1903dn 28 of 29 Die by the Sword and 89 of 124 Feints were not at a Feast, with a median loss of 0
   in the 3 s after the press (`when.txt`, `gate.txt`).

## Change

- `BotRotationMgrTimeline.cpp`, `BotTimeline.{h,cpp}`, `BotRotationMgrTimelineBuild.cpp`: a claim stands until its hit's last tick (an
  absorb until the landing); a protection counts per school and kind of hit (magic resist, magic or physical reduction, area
  avoidance, dodge or parry); a triggered aura's reduction is read; a member's own defensives stand beside each other.
  `self_deadly` in a row of a defensive that does nothing against the hit is false.
- `Object.cpp`: a creature's magic spell has no base miss chance against a player of its level or below. **Harder**, and for every
  creature spell, not only Feast. Own commit, so it can be left out.
- `_shared/trinkets.dsl`: the healer's trinket also when two members other than the tank are projected to lose 35% within 5 s.

## Offline checks

- `unit-tests.txt`: 15 assertions in 3 cases (`tests/game/BotTimelineClaims.cpp`); the whole offline suite passes (336 cases).
- `rules.txt` B: of the logged second defensives on one Feast the new claims hold 73 of 79, 63 of 66 and 13 of 21 (the first one alone
  keeps the member above the 10% floor, no healing counted).
- `rules.txt` A: the trinket gate is true at Feasts, but also at other party-wide damage: of the uses a 120 s cooldown leaves, 65 of 195,
  64 of 115 and 8 of 19 are at a Feast. So the Vessel will be on cooldown at some Feasts.
- `replay.txt`, 119 logged deaths, each row a **best case** (the answer always ready and in time):

| answer | deaths left | lowest health, median |
|---|---|---|
| as logged | 119 | 0.42 |
| Spell Reflection at each Feast (needs the Arms row below) | 107 | 0.47 |
| Vessel ahead of a Feast, 120 s cooldown | 100 | 0.47 |
| one own defensive per Feast when ready | 81 | 0.58 |
| all three | 66 | 0.66 |

More than half of the deaths remain even then: they start at reduced health or maximum health (Insatiable Hunger, no Ancestral Vigor).
The replay does not include the added 4 to 5% of ticks that no longer miss.

## Left to the files other runs own

- `71_arms.dsl`, in place of the on-cooldown Spell Reflection row:
  `when in_combat and knows(23920) and ready(23920) and not has_aura(23920) and projected_loss_pct(3000) >= 15 and count(party_members, alive and role != tank and projected_loss_pct(4000) >= 20) >= 2 -> cast 23920 self`
- `264_restoration.dsl`: Ancestral Vigor on every member before the first tick; no Chain Lightning during a Feast (0.5 per Feast
  window, reference 0); dispel Insatiable Hunger before the next Feast.
- `trinkets.dsl` is also changed on `slice/i1903eb` (the key boss's `raid_damage_ms` clause): keep both clauses in the healer part.

## One later combined party run can check

| number | before | expected |
|---|---|---|
| Vessel casts in the 6 s before a Feast, per Feast | 0.002 | 0.1 to 0.3 (reference 0.5) |
| second own defensive on one Feast (`rules.py` B) | 166 in 595 Feasts | at most a fifth of that rate |
| absorbed per member-cast, mean | 0.02 | above 0.05 |
| Feast ticks missed | 4 to 5% | 0 without Cloak of Shadows |
| deaths per member-cast at a Feast | 6.1% | below 4.5% |
| Spell Reflection up at the first tick (with the Arms row) | 2 to 3% | above 80% |

`readers/` holds the scripts (run in a directory with the decompressed archives, `RAW-WINDOWS.md`; the run ids are at the top of `ours2.py`).
