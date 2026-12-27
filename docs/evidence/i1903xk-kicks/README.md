# Interrupts for the two Stormbound Mystics 245139 (Den of Nalorakk, +21)

Code revision 5e55b822131. One round of 28 parties of `log-22980036` (`wave.stage`, `readers/round.sh`), from the gather before the first pull with two
Mystics to the pack's end. Readers: `python3 -I readers/run.py READER ARCHIVE`, `WINDOW=1` reads each play to the pack's end. `readers/casterlogs.py` reads the stored logs.

## Result: the check is not met in one point

| | stored logs (19 runs) | i1903wo, same route, same fight | this round |
|---|---|---|---|
| Arc Lightning 1297778 completed | 1 of 174 (0.6 %) | 0 of 122 | 1 of 131 (0.8 %; p 1.00 and 1.00) |
| Lightning Bolt 1246687 completed | 55 of 422 (13.0 %) | 52 of 380 (13.7 %) | 51 of 423 (12.1 %; p 0.68 and 0.53) |
| fight, median (worst) | | 153.4 s of 24 (173.0) | 150.4 s of 28 (202.8; permutation p 0.36) |
| deaths | | 0 | 1, not to Arc Lightning |

On this route i1903wo let no Arc Lightning of the pair through, so the round cannot show that the change lowers their number. The keys that lost members to it
(qa, qb) were on the `blood` route. Over all plays of the pair in i1903wo 4 of 209 completed (p 0.65).

**The point not met.** yj 169.4 s, Mystic 308: a stop stood ready and was not used. The Arc Lightning was kept for the Rogue, whose Kick came back at 171.35 s
in a cast that ended at 173.4 s. At 170.75 s a Poison Spear Volley drove the Rogue and the Warrior off.

| member | interrupt | stops |
|---|---|---|
| Rogue, 4 yd off | Kick back at 171.35 s, held out of its reach by the strike | Blind used at 126.0 s; no Kidney Shot was cast |
| Warrior, 4.3 yd off | Pummel ready, held by the same strike: refused `feet_held` with 1.85 s left | Storm Bolt used at 149.8 s, Shockwave at 162.3 s |
| Shaman | Wind Shear used at 164.6 s | **Capacitor Totem ready, not cast in the play**; it holds 2.1 s after its cast, so from 171.4 s it was too late |
| Death Knight | Mind Freeze used at 165.9 s | Death Grip used at 155.3 s; Asphyxiate cast by nobody in the round |
| Paladin | none | Hammer of Justice used at 150.0 s |

It struck three members for 0.39, 0.58 and 0.76 million health; nobody died. No defensive was ordered for it. One second before, the projection
held 92 % ahead for the Paladin and 0 % for the Rogue. The likely reason: it lets a jump go 10 yd between the members' middles, and the Rogue stood 11.4 yd from the Paladin.

## Refused kick orders (`handon-xk.txt`)

601 orders on the Mystics, 16 refused, 5 of them above the grave cost of 0.8: three `feet_held` (all three: Poison Spear Volley's strike), one `beyond_step_in_yards`,
one `too_late_to_arrive`. None for a burst or the healer's reach. One of the 16, a lesser cast, was handed on, after 4 ms; of the 5 none by a new order. In xm a Hammer of Justice
ordered before the refusal stopped the cast. In xc, xd and yj the planner named every other member: on cooldown, out of reach or kept for the Arc Lightning. In xb no reason is recorded. Three of the 5 casts completed: Lightning Bolts in xb and xc, the Arc Lightning in yj.
The keeper named for the 131 Arc Lightnings: near 107, far 14, nobody 10; the completed one had a near keeper.

## The death (`deaths-xk.txt`)

xj 123.2 s, Holy Paladin, Primal Echo 1246957 of a Grizzled Warbringer, 29 yd from the tank. Health over 6 s: 56, 42, 100, 89, 12, 3 %. In those 6 s a completed
Lightning Bolt 0.51, Searing Magma 0.45, Primal Echo 0.43 and its own Blessing of Sacrifice 0.13 million. Divine Protection used 4 s before, Divine Shield ready, no Forbearance.

## Causes and changes

1. A burst that was due, or a place beyond the healer's reach, kept a member from the walk to any cast (i1903wo qb). It does for lesser casts only: `BotKickPlan::OwnReasonBars`, `StepsIn`.
2. An interrupt was kept for an expected cast by any member that could walk to it, and given away when any other could "cover" (i1903wo qa, qi, qd). The keeper is now one
   near the caster (`Near`), a member that alone is near another grave caster is asked last, and a far member does not cover for a near one.
3. A deadly bolt took the interrupt of a dearer cast due in seconds (qa 146.6 s). It goes by its cost against a grave cast (`DearerThanDeadly`). Three existing unit tests asserted the
   older rule and were changed with it: two for a deadly bolt, one for a far cover.
4. A refusal makes the controller plan again at its next update instead of after 100 ms.
5. Death Grip stops a grave cast of a caster 8 yd off or more. Not seen in the round: it was cast for no Mystic's cast.
6. A grave cast that is expected and has neither interrupt nor stop is no longer halved in the damage projection (`BotKickBoard::UnheldCasts`), and a member a grave
   chain hit may jump to counts on the whole hit once nobody holds the cast (`StruckShare`). Unit tests only; at yj the jump reach left the struck members out.
7. The event row `kick_keep` names whose interrupt is kept for each grave cast, on every change.

**The caster left behind** (i1903xf kelg 1561.3 s, `kelg-xf.txt`): the Shaman's Wind Shear, the only interrupt in reach, went on a Lightning Bolt 4.9 s before the Arc Lightning
(change 2). The Warrior, Pummel free, was 24 yd away with 3.9 s left; the archive holds no reason, and the healer 47 yd behind that place fits `beyond_healer` (change 1). The
Warrior and the healer got orders, the Rogue as a jump's target none (change 6). Proved by unit tests on the planner's rules, not by a play.

## Checks

Unit tests: 1931 cases, all passed. Tidy gate: 4 of 4 files, nothing new. SQL check ok. `bot-state-teardown` ok. Boot: revision 5e55b822131b, no `Missing name`.

## Not proved

- That fewer Arc Lightnings complete (see above), and changes 5 and 6 in a play.
- Why the distance of xc's Warrior to the Mystic rose from 19 to 35 yd in 0.6 s before its refusal.
- Whole keys and the `blood` route were not played on this revision.
