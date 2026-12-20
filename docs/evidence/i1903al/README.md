# i1903al - Den of Nalorakk (map 2825) spawns, packs, patrols and abilities from pooled retail Mythic+ runs

Item 1903. Key level changes only enemy health and damage, so every logged Mythic+ run is evidence for placement and
behaviour. Sources pooled:

- Warcraft Logs, the task's per-key runs +2..+23 and the two stored references (+24 `Rq8vjW6TXLaMwYPA#1`, run 26582959;
  +25 `g1yVTahJpmx7ndZk#33`, run 27596246), plus the 30 +24 runs spawn-recon already cached
  (`build/spawn-recon/den-of-nalorakk/logs-mythic+.json`). Per run: enemy casts with resources (the caster's x/y),
  enemy damage done, interrupts, applydebuff events on enemies with resources (the enemy's x/y), and the players' melee
  swings on Frostfang / Thornclaw Gatherer / Nalorakk (amount vs unmitigatedAmount). Raw responses stay in the Warcraft
  Logs cache; `RAW-WINDOWS.md` names the derived unit dumps.
- Mythic Dungeon Tools `Midnight/DenOfNalorakk.lua` (pack lists `g`), Wowhead sightings through
  `tools/dungeon-recon place --offline` (cached), our world DB (`creature`, `creature_formations`, `smart_scripts`).

Scripts (this directory): `recon.py` (fetch + unit dump: per enemy unit its first combat event, its first own
position and the seconds between them, its casts), `positions.py` (per creature id: first-seen position clusters vs
our rows), `packs.py` (co-engagement pack links vs `creature_formations`), `abilities.py` (casts per creature and
spell vs our SmartAI/C++), `armor.py` (mitigation ratio per key). Positions: Warcraft Logs x/y are hundredths of a
yard, world_x = y/100, world_y = -x/100 (checked on The Hoardmonger: log 4246.5,-5240.9 vs spawn 4242,-5251 at the
arena centre).

## 1. Spawns, packs, patrols

A spawn point is where a creature stands at its first damage taken, at most 1 s after its first combat event (before a
pull moves it); the same creature id at the same point (median spread <= 1.5 yd) in N of the 24 runs with damage events
(+2..+25) is a retail spawn point (`place.py` -> `place-24.tsv`: 47 ok within 2 yd, 38 moves, 244 spawns never hit
early enough to place). The repeated points are exact to 0.1 yd across runs and keys; they agree with Wowhead's sightings
where those are single points (the four Bonded Beasttamers, the Stormbound Mystics within 1 yd).

### The Heart of Rage (Mythic Dungeon Tools groups 67-72)

| pack | retail | ours before | evidence | fix |
|---|---|---|---|---|
| g67 Ruthless Totemcaller + 2 Stormbound Mystic | (4617-4620,-4888..-4899) | 11000468, 11000452, 11000493 in place, no formation | co-engaged | formation |
| g68 Grizzled Warbringer (rider 245148) | (4670.7,-4888.6), 19 runs | 11000483 at (4777,-4874) | Mythic Dungeon Tools places g68 between g67 and g69 | moved |
| g69 Bonded Beasttamer, Loyal Saberfang, 2 Ruthless Totemcaller | (4740.4,-4879.3), (4740.2,-4882.5), (4738.8,-4874.9), (4740.8,-4886.0); 16-17 runs | Beasttamer/Saberfang at (4695,-4885); Totemcallers 11000642/11000644 on ledges at (4701,-4923)/(4690,-4849), z -10 | no retail run or Wowhead sighting has a Totemcaller on the ledges | moved, formation |
| g70 Stormbound Mystic, 2 Bonded Beasttamer, 2 Loyal Saberfang | Mystic (4817.9,-4869.3) = ours; Beasttamers (4813.2,-4865.4) 10 runs, (4814.6,-4873.7) 9 runs; Saberfangs (4811.6,-4862.2), (4813.9,-4875.9) | Mystic 11000460 only | 4 of 5 missing | 12197000-12197003 added, formation |
| g71 Stormbound Mystic, Bonded Beasttamer, Loyal Saberfang, 2 Ruthless Totemcaller | Mystic (4859.1,-4864.5) = ours; Beasttamer (4854.1,-4862.6); Saberfang (4853.5,-4865.8); Totemcallers (4853.1,-4859.0), (4854.6,-4868.3) | Mystic 11000470 only | 4 of 5 missing | 12197004-12197007 added, formation |
| g72 Stormbound Mystic, 2 Grizzled Warbringer | (4903.1,-4859.9), (4897.6,-4855.5), (4898.6,-4865.0); 17-20 runs | 11000481/482/486 at (4934-4940,-4851..-4859), 37 yd east | Wowhead's Mystic sighting (4903.3,-4859.3) | moved, formation |

Per-run counts agree: each run meets 3.3 Bonded Beasttamers, 3.3 Loyal Saberfangs and 3.1 Ruthless Totemcallers (ours
had 1, 1 and 3, two Totemcallers unreachable). No patrol: every Heart of Rage creature's first-hit point repeats exactly
across runs; the cast-time spread at g68/g69 (4644-4720) is pull movement, not a path.

### The stretch between The Hoardmonger and Sentinel of Winter (12195xxx, drafted from Wowhead sightings)

26 spawns moved to their retail points (2.4-40 yd; 6-22 runs each): 4 Territorial Matriarch, 1 Curious Yearling,
1 Thornclaw Gatherer, 1 Earthwhisper Tender, 2 Keen-Eyed Striker, 1 Avatar of Determination, 7 Frigid Mauler,
4 Frostfang, 3 Glacial Revenant, 2 Terra Rumbler (rows and run counts in the migration's comments, `place-24.tsv`).
Left alone: Curious Yearling 12195034 (its nearest retail point, 28 yd, belongs to the next pack), Sentinel of Winter
(3.6 yd, boss), Loa Speaker Nanea (5.6 yd, her trial script moves her).

### The Foraging (upstream rows 11000xxx)

Every placed Foraging spawn is within 2 yd of its retail point. Missing: none. Patrols: our five Thornclaw Gatherer
waypoint paths and two Spirit of Hunger paths stay (no first-hit evidence against them).

### Pack links (`packs.py` -> `packs-24.tsv`)

Two spawns are linked when their units' first combat events fall within 2.5 s in at least 80% of the runs that engaged
both (4 runs or more); the connected groups are the retail packs. All 30 multi-creature retail packs span <= 13 yd but one.

| retail pack (spawns) | ours before | fix |
|---|---|---|
| the 10 Foraging packs: 2 Thornclaw Gatherer (11000473/485); Keen-Eyed Striker + Gatherer (11000500/520); 2 Gatherer (11000510/513); Matriarch + Yearling + 2 Striker (11000542/543/514/533); Matriarch + 2 Yearling (11000551/557/567); Tender + 2 Gatherer (11000566/553/558); Tender + 2 Gatherer (11000592/562/564); 3 Striker (11000579/580/585); Matriarch + 4 Yearling (11000619/608/611/613/618); Spirit of Hunger + Tender + Gatherer (11000625/620/622) | no formation (each creature aggroes alone; the core's assist call may or may not bring the rest) | formations |
| the 5 Heart of Rage packs | no formation | formations |
| 15 stretch packs | Mythic Dungeon Tools formations | match, no change |
| Tender 12195019 + Gatherers 12195020/12195089 (22 yd) | two formations | left: the only pack over 13 yd |

### Pull groupings (the route)

The Heart of Rage at +24/+25 (both stored references): g67, g68 alone, g71 + g72 in one pull, Loa Speaker Nanea, then g70
(1403 s at +24, 1597 s at +25); g69 is engaged in 16-17 of 24 runs. The guide's Heart of Rage `pull`/`route` lines were a
stand-in over the wrong spawns: `den-of-nalorakk.guide.patch` (against root main's `dungeon_guides/den-of-nalorakk.guide`)
rewrites `pull 111-116` as the six packs and `route keystone 23-28` in the references' order (214 forces). The Foraging and
stretch route lines name the right spawns (their packs are unchanged; the moved stretch spawns keep their guids).

## 2. Abilities (`abilities.py` -> `abilities-all.tsv`, 54 runs +2..+25; `abilities-24.tsv`, the 30 +24 runs)

Every creature's casts are the same set at every key; first-cast and repeat times at +2..+12 match +24 within a second or
two. Ours vs pooled retail (first cast s after the creature's first combat event, median (p10-p90); repeat s):

| creature | spell | retail first | retail repeat | ours (SmartAI) | verdict |
|---|---|---|---|---|---|
| Avatar of Determination 241869 | Pulverize 1240280 | 12.4 (8.5-15.6) | 29.1 (28.4-33.3) | 3.5-15 / 28-33.5 | ok |
| | Glacial Tomb 1241463 | 6.7 (3.1-10.1) | 19.4 (17.0-24.3) | 0-10.5 / 16.5-24 | ok |
| Bonded Beasttamer 245145 | Shoot 1246847 | 0.0 | 2.4 (2.4-3.6) | 0 / 2-3.5 | ok |
| | Bestial Wrath 1246860 | 7.7 (5.2-29.0) | 26.4 (25.5-27.9) | 0-30 / 24-27.5 | ok |
| | Reposition 1266207 | 25.1 (11.3-40.1) | 25.8 (23.0-63.2) | 20-33 / 22-31 | ok |
| Curious Yearling 241809 | Mother's Wrath 1238053 | on death | - | on death | ok |
| Earthwhisper Tender 241814 | Earth Bolt 1241214 | 0.0 (0-1.4) | 7.3 (3.6-14.6) | 0-3 / 2.5-9 | ok |
| | Healing Breeze 1297696 | 12.6 (6.3-18.9) | 28.0 (7.3-32.7) | 0-19 / 26.5-35.5 | ok |
| Frigid Mauler 241872 | Frigid Roar 1309919 | 6.9 (0-8.8) | 25.5 (6.4-27.9) | 0-8 / 26.5-30 | repeat 1-2 s long, left |
| Frostfang 241874 | Bloodrush 1241226 | on aggro, once | - | on aggro | ok |
| Glacial Revenant 241876 | Cryo Surge 1239860 | 6.8 (1.2-9.9) | 20.3 (19.4-21.6) | 0-9.5 / 18-21.5 | ok |
| | Snowdrift 1266178 | on death | - | on death | ok |
| Grizzled Warbringer 245146 | Primal Echo 1246957 | 4.2 (0-10.8) | 23.1 (23.0-23.8) | 0-9 / 23-23.5 | ok |
| | Poison Spear Volley 1246986 | 10.9 (6.8-16.3) | 23.1 (19.4-23.5) | 6-14.5 / 18-23.5 | ok |
| Keen-Eyed Striker 241816/245752 | Razor Dive 1238440 | 6.1 (0.7-11.7) | 21.8 (20.6-23.0) | 0-9 / 20-23 | ok |
| | Scavenge 1239394 (245752) | on aggro | - | on aggro | ok |
| Ruthless Totemcaller 245143 | Magma Totem 1246820 | 6.6 (3.1-9.2) | 15.8 (15.8-16.2) | 0-9 / 15-16 | ok |
| Spirit of Hunger 245855 | Feast of Misery 1238687 | 7.2 (5.9-8.4) | 26.7 (25.5-27.9) | 4-7 / 25.5-27.5 | ok |
| | Starvation Effigy 1238760 | 3.2 (1.4-4.4) | 25.5 (24.3-26.7) | 0.5-3.5 / 23.5-26.5 | ok |
| Starvation Effigy 245567 | Insatiable Hunger 1238801 | 0 | 6.0 | 0 / 6-6.5 | ok |
| Magma Totem 248666 | Searing Magma 1246821 | on spawn | - | on aggro | ok |
| Stormbound Mystic 245139 | Lightning Bolt 1246687 | 0.0 | 7.3 (3.4-15.8) | 0-6 / 3-14 | ok |
| | Arc Lightning 1297778 | 9.7 (5.6-23.7) | 25.5 (2.7-29.1) | 0-23.5 / 24-29 | ok |
| Terra Rumbler 241911 | Rumbling Ward 1296518 | 6.8 (3.3-9.6) | 18.2 (18.2-21.9) | 0-9.5 / 18-23 | ok |
| The Winter Squall 250478 | Harsh Winter 1309947 | on aggro | - | on aggro | ok |
| Thornclaw Gatherer 241813 | Rotten Ground 1297701 | 10.5 (6.5-36.2) | 1.0 | Rotten Supplies 1297699 7-13 / 17-18.2, Rotten Ground 1297700 on its hit | ok: the logged 1297701 is the ground's periodic, landed with i1903h |
| Territorial Matriarch 241808 | - (casts nothing in 54 runs; Mother's Wrath comes from the Yearlings) | | | none | ok |
| Snow Orb Stalker 251189 | Create Bonfire 1253083 | once, after the Sentinel of Winter kill | - | none: the snow pyre 616428 is spawned | cosmetic, left |

Bosses and Loa Speaker Nanea are C++ scripts already measured by landed items (The Hoardmonger 40 s cycle, Sentinel of
Winter 63 s, Nalorakk 65 s, Nanea's trial); the pooled low keys agree with their +24 timings. Keystone affix creatures
(Xal'atath, Voidbound Emissary, Orb of Ascendance) appear at +5..+11 and are the Mythic+ mechanics area, not this item.
No ability row changed.

## 3. Armor vs key level

`armor-stat.tsv` (`armor_stat.py`): the enemy's own armor resource on the players' damage events is **1470 at every key
+2..+25** for Frostfang, Thornclaw Gatherer and Nalorakk alike (1,220-29,490 hits per creature and run). `armor.tsv`
(`armor.py`): the players' melee swings land at amount/unmitigatedAmount **0.700** at every key (the floor of every run;
runs whose floor is 0.72-0.76 carry a party-wide damage-taken debuff such as Mystic Touch, 0.700 x 1.05 = 0.735).
1470 / (1470 + ArmorConstant 3430) = 30% mitigation. **Armor does not scale with the key.**

Ours: `Creature::GetBaseArmorForLevel` = ExpectedStat CreatureArmor (1470.0 at level 90 and 91) x ArmorModifier (1 on
the 0/8/23 rows of all three), and the keystone's Challenger's Might (`ChallengeModeRun::ApplyScaling`) scales only health
and damage. Ours matches retail; no change.

## 4. Check

- `migrations.check` / `migrations.check.out`: both migrations RELEASED, the edited hash re-applied, spawn counts,
  moved positions and the 50 formation rows read back; no DBErrors on the touched guids.
- `walk-pull-rows.txt`: the first staged walk (Mythic, The Hoardmonger cleared, first migration only) - the planner
  pulled g67 (pack 3), g68, g70 (pack 5), g71 (pack 5), g72 (pack 3): the Mythic Dungeon Tools packs.
- `walk-full-pull-rows.txt`, `walk-full-packs.txt` (`walk_packs.py`): the walk from the entrance on Mythic, no keystone,
  both migrations, 22 pulls through The Foraging and the stretch: **18 retail packs met, 18 killed together in one pull,
  0 split** (12 not reached). The walk stopped after the Glacial Revenant pull at (4468,-5490): the tank died there and the
  party stayed `stranded nopath` 259-323 yd apart (`Group.stuck.stuck` rows at the end of the file) - see Blockers.
- `walk-hor2-pull-rows.txt`, `walk-hor2-kills.txt`, `walk-hor2-packs.txt`: a fresh instance after a restart, The
  Hoardmonger cleared, from Sentinel of Winter to Loa Speaker Nanea on the final spawns, 0 deaths: g67 (3 spawns, one
  pull), g68 alone at its retail point (4670.7,-4888.6), g71 (Magma Totem pull: Mystic 11000470 + 12197004-12197007, then
  g70 11000460 + 12197000-12197003 in the same pull), g72 at (4898.6,-4865.0) (3 spawns, one pull), Nanea. Retail packs:
  3 met, 3 together, 0 split. g69 was not pulled: `walk-hor2-g69.txt`, the tank's ranged pull is given up
  (`no_sight_point`) at 31 yd - the route crosses the upper layer (navmesh z -27.4 at the pack's x/y) above g69's floor
  (z -40.6), and the party walks past it, as 7-8 of the 24 retail runs never engage it.

## 5. Still open

- g69's z: Warcraft Logs gives x/y only; the floor (-40.6) is the lowest of the three navmesh layers at (4740,-4879) and
  the old Totemcaller rows were at z -10. A Wowhead or video sighting of g69's height decides between -40.6 and -27.4.
- Stretch pack Tender 12195019 + Gatherers 12195020/12195089 (22 yd, two formations) left unchanged; the walk killed it
  in one pull.
- `den-of-nalorakk.guide.patch` applies to root main's `dungeon_guides/den-of-nalorakk.guide` and is compiled with
  `compile_dungeon_guide.py` there; the slice's guide rows still carry the old Heart of Rage `pull 111-114`.
- Frigid Mauler Frigid Roar repeats 1-2 s longer than retail (25.5 s); within the landed item's tolerance, left.
- Loa Speaker Nanea stands 5.6 yd from her retail first-hit point; her trial script moves her, left.
