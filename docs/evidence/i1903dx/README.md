# i1903dx: Den of Nalorakk between The Hoardmonger and Nalorakk against retail Mythic+ (item 1903)

Offline run: no party was staged. Every "ours" value is a database row or code path; nothing here is a measured fight.

Sources: the 54 pooled retail runs of `docs/evidence/i1903al` (units-all.json in its raw archive; 24 of them, one per key +2 to
+25, carry hit positions), the +24 reference `Rq8vjW6TXLaMwYPA` fight 1, the +25 `g1yVTahJpmx7ndZk` fight 33, Mythic Dungeon Tools packs
(g numbers), client DB2, navmesh of map 2825. Bosses, the first stretch and BotDungeonMgr are not touched.

Files: `second-stretch.check` + `.txt` (row read-back), `den-of-nalorakk.guide.patch` (the root guide's change),
`creature-before.tsv` / `creature-after.tsv`, `timers.txt`, `dmg.txt`, `swings.txt`, `targets.txt`, `heart-order.txt`, `reference-route.txt`,
`clusters.txt`, `place.txt`, `tools/` (the readers).

## Spawns, packs, patrols

Counts per entry equal Mythic Dungeon Tools in the valley (g26-g42, g76), Enduring Winter (g43-g60, g77) and Heart of Rage (g67-g72).

| pack | retail | ours before | change |
|---|---|---|---|
| g69 11000642-645 | fought on the causeway (19 of 24 runs) | z -40, a floor with no path to the causeway: unreachable | z -27.4 |
| g26 12195000-002 | about 22 yd further west (one +11 run and Mythic Dungeon Tools) | beside g28 | moved; weak: one run |
| g27 12195003-007 | around (4199,-5461) (3 runs exact for the Matriarch, Yearlings 1-2 runs, Mythic Dungeon Tools) | (4208..4240,-5467) | moved; Yearlings +-3 yd |
| g28 12195008, 010-013 | round the Matriarches (4219.6,-5491.6) (5 runs) and (4221.7,-5487.2) (10) | spread to (4246,-5482), (4237,-5514) | moved |
| single units 12195016, 020, 021, 023, 028, 034, 035, 043, 047-049, 084, 089, 090, 092 | exact repeat in 7-22 runs (12195023: 2) | 0.2-29 yd off | moved |
| 12195074 Terra Rumbler | 8 runs within 5 yd of (4517.8,-5406.8) | 20 yd off | moved |
| g50 12195066, 067 | engaged in no run although our spots lie on the parties' path; Mythic Dungeon Tools has them east | on the path | moved east, +-4 yd |
| g51 Glacial Revenants 12195069, 070 | walk side by side (4453.5,-5487) to (4475.5,-5419), 18 runs, 7-8 of them at the south end | standing, 45 yd apart | patrol 24187600, formation |
| Avatar of Determination 12195065 | 11 runs, no point repeats, all on (4474,-5449) - (4482.5,-5488) - (4460,-5512.5) | standing at (4449.6,-5498.1) | patrol 24186900 |

Every other unit repeats exactly and stands. The patrol pauses (10 s south, 5 s north) are an estimate from how often runs meet
the pair at an end; walking speed is the core's default. All spawns of the stretch reach the route on the navmesh (`tools/reach.py`,
0 lines after the change).

## Abilities

Times in seconds, first cast / repeat (p10-p90 of 24 runs, `timers.txt`). Damage is the +24 median unmitigated hit (`dmg.txt`).

| creature | ability | retail | ours before | change |
|---|---|---|---|---|
| Avatar of Determination 241869 | Pulverize 1240280, 12 yd, 2.94M | 11.9-16.2 / 28.3-33.3 | 3.5-15 / 28-33.5 | 11.9-16.2 / 28.3-30.5 |
| | Glacial Tomb 1241463, 0.309M a tick | 5.8-10.6 / 17.0-24.2 | 0-10.5 / 16.5-24 | 5.8-10.6 / 17-24.2 |
| Frigid Mauler 241872 | Frigid Roar 1309919, interruptible, 9% complete | 5.8-9.7 / 24.3-29.3 | 0-8 / 26.5-30 | 5.8-9.7 / 24.3-27.9 |
| Frostfang 241874 | Bloodrush on aggro; Frostbite 1265400 on the tank, 0.497M | same | same | none |
| Glacial Revenant 241876 | Cryo Surge 1239860, magic dispel, not the tank (552 of 554), 0.387M | 3.8-10.6 / 19.4-21.8 | 0-9.5 / 18-21.5 | 3.8-10.6 / 19.4-21.8 |
| | Snowdrift 1266178 on death | same | same | none |
| Terra Rumbler 241911 | Rumbling Ward 1296518, 4.7 targets, 0.193M a pulse | 4.9-9.6 / 18.2-20.6 | 0-9.5 / 18-23 | 4.9-9.6 / 18.2-20.6 |
| Stormbound Mystic 245139 | Lightning Bolt 1246687, interruptible, random player, 0.92M | 0-0.9 / 2.8-4.0 | 0-6 / 3-14 | 0-0.9 / 2.8-4 |
| | Arc Lightning 1297778, interruptible, 3 targets, 1.62M | 6.3-20.5 / 25.5-30.7 | 0-23.5 / 24-29 on the tank | 6.3-20.5 / 25.5-28, random player |
| Ruthless Totemcaller 245143 | Magma Totem 1246820; Searing Magma 0.254M | 4.6-9.2 / 15.8-16.2 | 0-9 / 15-16 | 4.6-9.2 / 15.8-16.2 |
| | melee | both weapons, each every 2 s, 1.04M and 0.51M | main hand only, DamageModifier 1.42 | off hand on, DamageModifier 2.74 |
| Bonded Beasttamer 245145 | Shoot 1246847 on the tank, 1.54M | 0 / 2.4-3.6 (median 2.4) | 0 / 2-3.5 | 0 / 2.4-2.8 |
| | Bestial Wrath 1246860 (with its Saberfangs), enrage dispel | 6.4-9.5 (p75) / 25.2-27.9 | 0-30 / 24-27.5 | 6.4-9.5 / 25.2-27.9 |
| | Reposition 1266207 (moves 20 yd) | 11.1-40.1 / 23.1-38.5 | 20-33 / 22-31 | 13-40 / 23-29 |
| Grizzled Warbringer 245146 | Primal Echo 1246957, 0.232M | 3.8-14.7 / 23.0-23.5 | 0-9 / 23-23.5 | 4-10.5 / 23-23.5 |
| | Poison Spear Volley 1246986, 2.83M | 9.4-16.8 / 18.2-23.5 | 6-14.5 / 18-23.5 | 9.4-16.8 / same |
| rider 245148 | Melee 1311572 | on the tank every 2 s, 0.91M (54 of 54 runs) | not cast; auto attack at DamageModifier 1 | cast by SmartAI 245146 id 2, DamageModifier 2.4, auto attack off |
| Earthwhisper Tender 241814 (also first stretch) | Earth Bolt 1241214, interruptible | 0-1.4 / 3.2-9.9 | 0-3 / 2.5-4.7 | first 0-1.4 |
| | Healing Breeze 1297696, interruptible | 8.1-18.6 / 26.7-32.8 | 0-19 / 26.5-35.5 | 8.1-18.6 / 26.7-32.8 |
| Keen-Eyed Striker 241816 (also first stretch) | Razor Dive 1238440 | 4.2-12.4 / 20.6-23.1 | 0-9 / 20-23 | 4.2-12.4 / 20.6-23.1 |
| The Winter Squall 250478 | Harsh Winter 1309947, 0.309M | on aggro | same | none |
| Loa Speaker Nanea 244889 | Lightning Bolt, Earthquake, Volatile Totem | 0 / 6-11; 6.0-7.3 / 15.8; 12.1-14.8 / 30.3-34.0 | C++ matches | none |

Rumbling Ward, Frigid Roar, Reposition and Bestial Wrath were already scripted. Not reproduced: an interrupted Lightning Bolt or Arc Lightning
is recast later or sooner than a completed one (SmartAI repeats have no such condition). Arc Lightning's random target rests on 16
completed casts. DamageModifier 2.74 and 2.4 are the retail hit over 0.379M, the hit per modifier point that the Mauler, Revenant and Rumbler share.
Damage per hit was compared with retail only for melee; the spell hit sizes against ours are in `i1903k`, whose open physical-hit
question (Shoot, Pulverize) this run did not re-measure.

## Route (forces needed: 729)

| pull | before | after | reason |
|---|---|---|---|
| 16 | g26, g27, g28-g30, g32, g76: 94 | without g26, g27: 67 | the +24 and +25 references engage neither |
| 18 | g37, g40, g42: 41 | g40, g42: 23 | the +24 skips g37 |
| 23, 25 | g67, g69 | kept | the references ride or Shroud of Concealment past; bots do neither and walk through both |
| 26-28 | g71+g72, Nanea, g70 | g70, g71+g72, Nanea | differs from the +24 reference on purpose: +21 to +25 (5 runs) fight g70 after Nanea (the +24 party passes it under Shroud of Concealment), +2 to +20 (19 runs) fight it before g71 (`heart-order.txt`). It stands across the causeway and bots have no Shroud |

Total 846 before, 801 after (the +24 party ends on 764, without g67 and g69). `lust route 20` keeps its pull.

## Objectives (code walk)

Water Door on The Hoardmonger's kill, snow pyre gossip and 3 s meditation, Cave Door on the hub return after the Sentinel, Harsh Winds, and Nanea's
trial were read in `instance_den_of_nalorakk.cpp` and `den_of_nalorakk.cpp`: no step found that stalls a party. The trial starts when a player comes
within Zul'jarra's arrival range; its states only go forward, and a wipe on Nanea leaves her hostile for a new pull. The one gap: the
intro's follow-up event sits on Nanea, so a trial started without her loaded would stay in state 1; she and Zul'jarra are static spawns of the same arena.

## For the next combined run (+24)

- forces at Nalorakk's pull 801 if every route pull dies; route 16 is 15 creatures, route 18 is 6
- g26, g27 and g37 not engaged; whether the g51 pair or the Avatar walks into a fight
- rider: `1311572` hits only the tank, one per 2.0 s while in reach, about 0.91M unmitigated; no melee from 245148
- Totemcaller: two swings per 2 s, the second half as large (about 1.04M / 0.52M)
- first casts inside the ranges above, above all Pulverize not before 11.9 s and Lightning Bolt every 2.8-4 s when uninterrupted
- g69 is engaged on the causeway (z about -27)
