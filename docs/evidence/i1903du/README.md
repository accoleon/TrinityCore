# i1903du: the second Ravenous Bellow, the personal defensives and `.bots atboss` (item 1903)

Offline run: no party was staged. Everything below "What changed" is checked by build, boot and unit tests only
(`planner-tests.txt`); its effect in a fight is not measured. Data: the first pulls of the i1903dj, i1903dh and i1903dm
archives (`RAW-WINDOWS.md`) and ten +24 reference kills.

## The second bellow (1234681), members but the tank

16 first pulls (i1903dj waves 4 and 5) against 10 reference kills. `second_bellow.py`, `our_mitigation.py`, `ref_mitigation.py`, `spores.py`.

| | ours | reference |
|---|---|---|
| health when it lands, median (lowest) | 100% (90.3) | 100% (87.5) |
| hit after mitigation | 1053k | 850k |
| of it absorbed, mean | 18k | 266k |
| Spoiled Supplies, 20 s before | 654k | 812k |
| Toxic Spores, 20 s before | 531k | 94k |
| Toxic Spores applications per pull, 28-61 s | 3.4 | 5.6 |
| Toxic Spores ticks per member, 28-61 s | 4.3 | 0.9 |

Members do not arrive hurt. They take more per hit because no personal defensive stands and nothing absorbs. A hit of 1053k
leaves about 15% health and the bleed's first ticks (about 186k each) kill. Ours take fewer Toxic Spores applications but
far more ticks: the difference is how long the poison stays, not the mushrooms (a dispel matter, not changed here).

Members that died in the hit or its bleed, by own defensive standing at the hit (`survival-by-coverage.txt`, i1903dj
runs 4, 6, 8, 9 and i1903dh run 6):

| bellow | personal | none |
|---|---|---|
| first | 0 of 133 | 1 of 35 |
| second | 2 of 14 | 75 of 128 |

The 14 are 13 Outlaw and one Feral, so the table does not separate the defensive from the specialization. The "none" members
of the first bellow often cast one during the bleed and mostly had Spirit Link Totem. Raid cooldowns alone at the second did
not carry the Arms Warrior: 5 of 7 died with Healing Tide Totem and Rallying Cry both up.

## Why no personal defensive stood

- Feint 1966 and Survival Instincts 61336 keep their cooldown on a charge category (15 s, 180 s; `SpellCategory` 2190, 1469).
  The cooldown lane's `RecoveryMsOf` reads only the spell's own 1 s and 6 s, so `defensive_held` never held them: Feint went
  out at 36-39 s and was not back for the hit at about 50 s, Survival Instincts at 7-9 s.
- The projected-deadly exception let every ready defensive out at once: Feint, Cloak of Shadows and Evasion at the first
  bellow in 16 of 16 pulls.
- A window left the plan when its cast began, so `defensive_held` already held for the bellow after it.
- The defensive orders weighed the hit without its bleed: the need appeared 0.87 s before the landing.
- `defensive_hit.no_defensive` was cleared after the landing, so it always read false.

The reference Arms Warrior casts Die by the Sword at the first bellow in 7 of 10 kills and at the second in 2, so it is not
moved to the second.

## What changed

- `BotDefensivePlan::HeldForWindow`: one personal defensive a window, the soonest back first; the others wait unless the
  member is at 25% health or less. A charge's recovery counts. With no raid damage window known it holds nothing.
- The defensive orders read the party's raid damage windows with their whole damage, up to 6 s ahead.
- A window whose cast began stays the current one to its end.
- `BotCooldownPlan::ReactiveHeld`: no reactive group-deadly window through a window met at full health, unless a member is at
  25% or less (Spirit Link Totem at the first bellow).

Planned by the test over hits at 10, 50, 91 and 131 s: Feral Barkskin, Survival Instincts, Barkskin, none; Outlaw Feint at each;
Arms Die by the Sword and Restoration Astral Shift at the first and fourth. **Arms and Restoration still have no personal
defensive at the second and third**: only the raid cooldowns answer there.

## `.bots atboss`

`after-atboss-dj-w45.txt`. Three causes kept parties busy after it:

1. Curious Yearling 241809 has a faction with no enemies: the path clear tested `IsHostileTo` and skipped it, the puller takes it.
2. A Starvation Effigy 245567 (a summon with no spawn id) stayed alive and held parties in combat.
3. A member dead at the staging was teleported as a corpse and stood up at the old fight; the regroup and carry of the cut
   pull went on.

It now kills both kinds, raises the dead, drops resurrection offers, resets cooldowns and the run's pull and recovery state.

New form: `.bots atboss <member> [<data id> <count>] [<DungeonEncounter id>]`. With an encounter id the bosses before it die
through `ClearEncounters` (a stage file's `cleared`), in a running keystone too, and the keystone route's pulls of those bosses
with them. `atboss-sentinel.stage` and `atboss-nalorakk.stage` use it after `../i1903cx/den-key24.stage`; both pass
`bots stage check`, neither was run. Loa Speaker Nanea's trial before Nalorakk is still played. Forces are not credited on
purpose or checked: such a run measures a boss, not a keystone's completion.

## For the combined run

First pulls only; DB is the run's telemetry database, RUN its run_id. "Expected" is a prediction.

| metric | window | command | before | expected |
|---|---|---|---|---|
| atboss to the boss pull | atboss to first pull | `after_atboss.py DB RUN` | median 204 s (140-452), 2 of 18 never pulled | 60-80 s, all pull |
| route trash fought after atboss | same | same | every party | none |
| Feint standing at the hit | second bellow | `our_mitigation.py DB RUN` | 4 of 13 | nearly all |
| Feral personal standing | second bellow | same | 0 of 13 | Survival Instincts in nearly all |
| Cloak of Shadows and Evasion at the first | first bellow | `../i1903dj/defs.py` | 16 of 16 | near 0 |
| Spirit Link Totem at the first | first bellow | `survival_by_coverage.py DB:RUN` | most pulls | only with a member at 25% or less |
| hit after mitigation, Outlaw / Feral | second bellow | `our_mitigation.py DB RUN` | 1002k / 1091k | about 500k / 370k |
| hit after mitigation, Arms / Restoration | second bellow | same | 1073k / 1065k | unchanged |
| deaths with no personal | second bellow | `survival_by_coverage.py DB:RUN` | 75 of 128 | the open risk: Arms and Restoration |
| bellow deaths per pull | whole pull | `../i1903dh/hoard.py` | 1.7 and 2.1 | lower |
| boss health at the wipe, median | whole pull | same | 74.1% and 75.5% | lower |

Watch the first bellow: it loses Spirit Link Totem and the stacked defensives at once (0 of 133 died with a personal standing).
