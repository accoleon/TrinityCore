# i1903hj: the Arms Warrior and the Outlaw Rogue in the first gather (Den of Nalorakk, map 2825, +24)

Base `slice/i1903hc`. Read offline: party run 3 and i1903hc's three waves against mplus-ref 26582959 (`Rq8vjW6TXLaMwYPA#1`). Then two waves of
six +24 parties (`den-key24.stage`, one suffix each, bound 8), one per build, 0-40 s after the first stand. Six parties show mechanics; the
damage medians of six carry a spread of 0.9-1.3 M. Window tables: `out/factors.txt`, `out/parties.txt`, `out/mechanics.txt`.

## Result

Damage a second (M), median of the +24 parties; the reference is 1.74 Arms, 1.62 Outlaw on 14 creatures:

| | parties | creatures | Arms | Outlaw |
|---|---|---|---|---|
| party run 3 | 6 | 8.5 | 1.09 | 0.92 |
| i1903hc's waves | 18 | 6 | 0.93 | 0.81 |
| wave 1 (first build) | 6 | 6 | 1.09 | 0.86 |
| **wave 2 (final build)** | 6 | 6 | **1.11** (lowest 0.92) | **0.95** (lowest 0.83) |

i1903hc is the base, so it is the comparison: Arms +19%, Outlaw +17% on the same pack size. No rotation or spell of the Outlaw changed and
its idle time did not fall, so its gain is most likely the draw of six parties; part of the Arms Warrior's may be too.

**Pack size.** The reference's strikes scaled to our number of creatures (`readers/size.py`: caps with the square root rule) give 1.27 M for both on
wave 2's packs. Size explains 75% of what is left of the Arms gap and 53% of the Outlaw's (61% and 57% in i1903hc). Like for like: Arms
0.73 -> 0.87 of the reference, Outlaw 0.70 -> 0.75. A pre-stacked pack of 14 was not run: a stage file starts a party at a boss or a guide step and has
no line that stacks creatures.

## Answers

1. **Cooldowns and haste: the same, with three differences** (`out/buffs-party-run-3.txt`, `out/order-*.txt`; the log's buff pages end 31 s after the stand).
   Bloodlust .89 against .8, Liquid Luster .89-.94 against .9, Avatar .65 / .6, Adrenaline Rush .94 / .88. Different: Jackpot 1.00 / .05 (a Roll the Bones result),
   the Outlaw's critical share that follows (.57 / .42), and Bladestorm: the reference's comes at +5, +16 and +30, ours came once, late or not at all.
2. **Creatures found at the cast**: the bursts are not cast early or from the edge. Bladestorm, Reap the Storm and Blade Rush strike all of the pack on both
   sides (14 of 14; 6.5 of 6). Cleave was cast with nobody in reach in 9% of party run 3's casts.
3. **Outlaw, Between the Eyes and builders**: no rotation gap. Over whole runs the casts a minute match (12.2 / 11.4). In the window the missing presses are
   time out of reach leaving Rotten Ground (6.5 s idle in party run 3, 0.8 s in the reference), plus the reference's Ace Up Your Sleeve resets.
4. **Killing Spree** is no value defect: over whole runs its non-critical hit is .86-.88 of the reference, as Between the Eyes .87, Sinister Strike .87 and
   Main Gauche .90. **Instant Poison** .80, about 0.3% of the damage: not followed.
5. **Mortal Strike's count** is a recording difference: the log writes Unhinged's Mortal Strikes (about five a Bladestorm) as casts.

## Causes and changes

| cause | evidence | change |
|---|---|---|
| Bladestorm held (`Group.pull.open_refused`, `rotation_area`) for an un-pulled creature 15-30 yd off: its 8 yd counted 15 yd of walk in every direction | held in 5 of 6 +24 parties of party run 3 | `AreaOpenAllowed`: in a party a melee member's walk counts only where the area round its victim or the tank reaches. Raids and casters (Starfall) unchanged |
| Fervor of Battle's Slam missing after 13-19% of Cleaves on 3+ creatures: the primary target stood past melee reach | five logs: 811 of 816 Cleaves bring it, and 14-17% of those Slams land 6 yd or more away (`out/slam-distance.txt`) | the Slam ignores melee range; a primary target the Cleave missed leaves it to the nearest struck |
| Slayer's Strike after a Cleave: same cause | logs 1-.75^n: .68 on 3-5, .91 on 6-9; ours .58, .77 | every Cleave target rolls and is struck where it stands |
| Master of Warfare upgraded Slam too often: 15% rolled per creature struck, by Cleave and Colossus Smash too | 222 logged intervals: one upgrade per 5.0 uses, pseudo-random step 5.2% best; Cleave and Colossus Smash 0; Unhinged's Mortal Strikes count (`out/warfare.txt`) | step 5.57 (20% on average), one roll a use, area strikes none. This lowers Heroic Strike's share |
| Cleave cast at a victim out of its 8 yd | 182 of 2062 casts struck nothing | rotation rows, below |
| Pool escapes gave up the target's reach: the six asked spots were refused for un-pulled creatures | 262 of 818 escapes in i1903hc | a refused spot costs a quarter of an asked one; a dealer that still leaves prefers a spot in reach of another creature of the pack |

After the final build (`out/mechanics.txt`): Slam missing 0 of 123; Slayer's Strike .70 and .89; upgrades .19 a use; Bladestorm 2 or 3 in every party
(strikes a minute 14 -> 26, reference 42); no un-pulled creature struck by an area (`Group.pull.area_hit` 0 in both waves).

**Weak: the escape preference.** The spot taken is in reach of a creature in 18% of the escapes that give up the target, 13% before; those escapes
are 27% of all, 32% before. A pool-free spot in reach exists in 85 of 91, so most of this loss is still there; idle time is 1.9 s Arms, 2.9 s Outlaw
(i1903hc 3.2 and 1.7). The first build's walk rule compared with the aggro radius and never applied: `GetAttackDistance` returns 5 yd in this dungeon, because its
creatures carry `HealthScalingExpansion` 0 in `creature_template_difficulty` (maximum level 30). Not changed here.

## Left

- Bladestorm is still held for a creature close to the pack in 4 of 6 parties for some seconds, and starts at +22 s in one party.
- Reap the Storm and Execute follow from Bladestorm's and Slayer's Strike's counts; Outlaw: critical share (Jackpot), Blade Rush creatures.

## What the next party run must show

| rows | expected | else |
|---|---|---|
| `open_refused`, spell 446035, first gather, +24 | Bladestorm within 10 s of the stand in most parties, 2 or more in 40 s | print `target_yd` and `tank_yd`: a creature beside the pack |
| `Group.pull.area_hit` with 50622 | none | the walk rule is too wide: take the victim's distance out |
| `readers/mech.py` | Slam missing under 1%, upgrades .17-.22 a use, Slayer's Strike .65+ on 3-5, Cleaves on nothing under 4% | |
| single-target boss damage of Arms | Heroic Strikes fall with the upgrade rate, and some damage with them: not measured here | compare per boss: the reference's own Heroic Strike count decides |

## Merge note

Rotation rows changed: the five `cast 845 victim` rows of `native/71_arms.dsl` (Cleave), each with `and target_distance <= 8`. Generated file
`2026_12_18_01_characters_bot_rotation_generated.sql` regenerated: after a merge run `compile_dsl.py --migration` again, do not merge it by hand. No Feral and no Outlaw row.
Code: `BotDungeonMgrMoveGate.cpp`, `BotRotationMgrDsl.cpp`, `BotAIHazard.cpp`, `BotAIInternal.h`, `BotHazardMgr.*`, `spell_warrior.cpp`. No new `Bot.*` key; the slice's
`bots.conf` got five keys of the base the live conf may lack (report).

## Checks

Offline tests 748326 assertions in 657 cases pass; build and boot at 7648d53e42a, `Missing name` 0, FATAL 0; `dslcheck.py --check-engine`, `rotation-dsl-tree`, `dslcheck-pool`,
`dslcheck-siblings`, `dslview-kits`, `compile_dsl.py --verify-migrations` pass; `wow-sql-migration check` ok; `bot-state-teardown` 0 findings; `bot-event-log-schema` ok
(nothing to compare against the merge base). Raw telemetry: `RAW-WINDOWS.md`.
