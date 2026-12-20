# i1903aq: combined measurement of round 3 through The Hoardmonger (item 1903)

Base: bots be3c1e6ff90 (slice/i1903an landed). Cherry-picked, linear: slice/i1903ap (3 commits: keystone start and guide boons
as BotInstanceController lanes), then slice/i1903ao (20 commits: i1903ai/ak/ah/ao work). Conflicts: `spell_monk.cpp` (Mystic
Touch / Counterstrike scripts beside the landed Brewmaster 12.1 set scripts) and `spell_druid.cpp` (Nature's Cure script beside
the Feral 12.1 set scripts): both sides kept, registrations kept. Staging: `../i1903ai/den-key2.stage --suffix a` (+2) and
`../i1903ai/den-key24.stage --suffix b` (+24; affixes 9 10 147), staged one after the other (one stage run at a time); no GM
command after the stage. Slice loggers `spells.{rogue,monk,druid,shaman,dmgcalc}=2`. Telemetry run_id 3. Raw windows:
`RAW-WINDOWS.md`. Both parties were logged out after the reading window (B after its second wipe, A after the boss).

## Merge, migrations, boot

- i1903ao's four world files collided with the landed `2026_12_19_20_world_midnight_item_and_set_procs.sql` (stale ids):
  renumbered `2026_12_20_01_world_monk_counterstrike_procs`, `_02_world_monk_purified_spirit_single_target`,
  `_03_world_monk_mystic_touch_counterstrike`, `_04_world_improved_cure_scripts` (`wow-sql-migration check`: ok).
- `compile_dsl.py --migration`: the generated rotation migration already carries the merged source (54 rows); `--verify-migrations` ok.
- `boot-check.txt`: `../i1903ao/boot.check` (names renumbered) 58/58 PASS. `keystone-boon-check.txt`: `keystone-boon.check`
  (i1903ap's check for both parties) 16/16 PASS.

## Keystone start and incense (`readings.txt`)

| | holder -> consumables | ready | ready check | countdown | insert | timer | boon order | boon landed (1271545 on all five) |
|---|---|---|---|---|---|---|---|---|
| a (+2) | 21.5 | 56.6 | 56.8 | 57.4 | 62.5 | 72.6 | +38.8 | +44.3 |
| b (+24) | 14.5 | 44.6 | 44.8 | 45.5 | 50.5 | 60.6 | +211.1 | +215.9 |

Seconds from the holder row; boon from the timer start (reference incense 31 s). At the insert every member of both parties
carries Mark of the Wild, Battle Shout, Skyfury, Well Fed, the flask and Void-Touched at 100 % health (check rows 6 and 14).
Party b's boon waited 211 s: the walk_clear on the way to the incense pulled two Thornclaw Gatherers (cleared at +66 s at +24)
and then the Spirit of Hunger pack 11000504, which took 131 s.

## Party b (+24)

- Spirit of Hunger pack 11000504 (the reference route's pull 5; here walk_clear pull 2, before the incense): engaged +74.1 s,
  Spirit of Hunger dead after 131.1 s. Starvation Effigies: 6 killed, lifetimes 5.7 / 6.4 / 8.8 / 13.0 / 13.0 / 16.3 s
  (median 10.9; i1903ai 8 / 6 / 21 / never). Insatiable Hunger 1238801: 23 applications, 19 dispelled, none ran out: Purify Spirit
  77130 by Kukokarnb 10, Remove Corruption 2782 by Tuflashorb 9 (i1903ai: 0 dispels). Deaths: Tretrarreisb and Saedragliaxb
  at +11.6 s, both to Feast of Misery 1238725 (5 ticks of 272-291k a second, no heal between, `windows.txt`). Damage taken
  21.4M Feast of Misery (85 hits), 3.0M Spirit melee.
- Route pulls 1-9 cleared, with single deaths at +294 s (Tretrarreisb, Earthwhisper Tender), +498 s (Saedragliaxb, Keen-Eyed
  Striker) and +548 s (Tretrarreisb, Keen-Eyed Striker).
- **Wipe on route pull 10** (+650.6 s): the Curious Yearling pack (14 spawns, 5 linked) plus Spirit of Hunger 11000518,
  which is not in the pack and joined 7.7 s in, then a Starvation Effigy, Territorial Matriarch and two more Tenders (10 units
  engaged in 17 s). Deaths +19.6 Tretrarreisb, +22.9 Saedragliaxb (Spirit of Hunger), +29.2 Viadokb (Earthwhisper Tender),
  +31.6 Tuflashorb, +37.6 Kukokarnb. Taken in 38 s: Spirit of Hunger melee 6.5M in 8 hits (816k a hit on the tank), Feast of
  Misery 6.2M, Earthwhisper Tender 1241214 4.1M in 8 hits; healer effective 7.46M. Party a cleared the same pack (with the
  same Spirit of Hunger joining) at +2 as its pull 8, 0 deaths. Party b released, ran back and wiped again at +777-829 s;
  then logged out. B never reached The Hoardmonger.

## The Hoardmonger, party a (+2): encounter 1 (`encounter-1.txt`, `encounter-1.json`)

Pull at +604.1 s after the timer (i1903ai 603.2, i1903ab 559, reference 270). Kill 26.0 s; party a had 0 deaths from the timer to the
kill. Damage taken: tank 592k, all absorbed (Hoardmonger melee 485k in 2 hits, Stagger 107k). No stored reference for encounter
3207 (`--ref`: "no stored reference"), so the comparison is the reference's Hoardmonger window (+24) as in i1903ai.

| spec | i1903ab dps (29.7 s) | i1903ai dps (33.4 s) | i1903aq dps (26.0 s) | ref boss / all (+24) |
|---|---|---|---|---|
| Brewmaster | 127,776 | 83,123 | 173,352 | 115,164 / 191,277 |
| Feral | 295,861 | 265,318 | 342,291 | 227,323 / 448,591 |
| Restoration | 17,044 dps, 20,668 hps | 11,233 dps, 24,246 hps | 9,507 dps, 7,987 hps (99.9 % overheal) | 24,196 / 48,657 dps |
| Arms | 181,862 | 193,370 | 239,006 | 259,096 / 442,814 |
| Outlaw | 196,172 | 174,759 | 168,455 | 210,758 / 416,974 |

Casts per minute on the boss (rotation cast_verified; reference from `i1903q-ref-casts.json`, 236 s window):

| spell | i1903ab | i1903ai | i1903aq a | i1903aq b, Spirit pack (131 s) | reference |
|---|---|---|---|---|---|
| Chain Heal 1064 | 0 | 1 cast | 0 (telemetry 1 cast, 0 healing) | 6.0 | 9.4 |
| Celestial Infusion 1241059 | - | 3.6 | 4.6 | 1.8 | 2.3 |
| Blade Flurry 13877 | - | 7.2 | 4.6 | 1.4 | 3.6 |
| Pistol Shot 185763 | 12.1 | 5.4 | 9.2 | 1.8 | 19.8 |
| Mortal Strike 12294 | 20.2 | 10.8 | 11.5 | 1.4 | 19.3 |

## Per hit before armor, boss only (`prehit-a-plus2.txt`; `prehit-b-plus24.txt` pooled; `../i1903ai/prehit_boss.py`)

| spec | ability | i1903ai boss | i1903aq boss |
|---|---|---|---|
| Brewmaster | Tiger Palm / Keg Smash / Blackout Kick | 0.46 / 0.89 / 0.99 | 0.76 / 0.98 / 1.02 |
| | Coalescence / Aspect of Harmony / Touch of Death | 0.41 / 0.04 / - | 1.00 / 0.07 / 0.70 |
| | Purified Spirit 450820 | - | 6.11 (4 hits of 156k; reference ticks 25.5k) |
| | Overwhelming Force / Harmonic Surge | - / 0.99 | 0.68 / 3.28 (n 2) |
| Feral | Shred / Rip / Rake dot | 1.45 / 1.23 / 1.45 | 1.51 / 1.56 / 1.61 |
| | Ravage / Ferocious Bite / Frantic Frenzy | 0.39 / 0.45 / 0.40 | 0.33 / 0.60 / 0.42 |
| | Dreadful Wound / Tear / Unseen Slash dot | 1.70 / 1.59 / - | 1.87 / 1.61 / 1.84 |
| Restoration | Flame Shock dot | 0.88 | 0.92 |
| Arms | Mortal Strike / Overpower / Execute | 0.82 / 0.98 / 0.97 | 0.86 / 0.86 / 0.92 |
| | Deep Wounds / Perfected Guillotine | 0.25 / 0.44 | 0.27 / 0.68 |
| Outlaw | Sinister Strike / Dispatch / Between the Eyes | 0.67 / 0.75 / 0.69 | 0.72 / 0.71 / 0.70 |
| | Pistol Shot / Main Gauche / Killing Spree | 0.71 / 0.71 / 0.46 | 0.72 / 0.67 / 0.48 |

## Mechanics of round 3 (`readings.txt`, `tank-geometry.txt`)

- Blade Flurry copy / source before armor (Server.log debug line, both parties): none 0.360 (n 136), Adrenaline Rush 0.432 (22),
  Flawless Form 0.450 (508), both 0.540 (493); reference 0.360 / - / 0.477 / 0.522; i1903ai 1.095 overall. Matches i1903ak's
  offline prediction.
- Counterstrike 383800 on landed Tiger Palms: Viadoka 46/72 (64 %, whole run including pulls after the boss), Viadokb 126/201
  (63 %); i1903ai 56 % / 64 %; reference 91 %.
- Tank facing (`geo_window.py`, i1903ao's geo.py bounded to the reading window): Viadoka snapshots with an attacker in melee
  reach behind 3/10 (30 %; i1903ai 27/51, 53 %), attackers in reach behind 14 % (36 %); melee hits that landed while dodge read
  >= 100: 16 of 69 landed (i1903ai 111 of 217; 54 of them with an attacker behind, now 0). Viadokb 3/49 snapshots behind (6 %),
  16 of 102 landed hits at dodge >= 100, none with an attacker behind.

## Top gaps (ranked by survival, then time, then damage)

1. +24 wipe on route pull 10: the planner pulls the 14-spawn Curious Yearling pack while Spirit of Hunger 11000518 (not in the
   pack) is within reach, and it joins 7.7 s in; at +24 Spirit of Hunger's melee (816k a hit) and Feast of Misery on all five
   with an Effigy and four more units engaged kill the tank in 29 s. Likely cause: the route pull's pack / patrol reach check
   (pull planner) ignoring a nearby non-pack Spirit of Hunger; tank and healer cooldown use in the pull unread.
2. Feast of Misery 1238725 kills melee at +24: two melee died 11.6 s into the Spirit pack fight from five 280k ticks with no heal
   between them (healer effective 10.9M over the fight, 41 % overheal). Likely cause: Restoration triage of a party-wide 25 %-a-second
   drop on two members at once; unread.
3. Time to the boss: 604 s at +2 vs the reference 270 s (unchanged from i1903ai); at +24 the boon waited until +212 s because
   the walk_clear to the incense pulls two packs before it.
4. Brewmaster: Counterstrike on 63-64 % of Tiger Palms vs 91 %, Aspect of Harmony 0.07 per hit, Purified Spirit 450820 lands
   6.1x the reference tick on the boss (156k a hit vs 25.5k; single target now, but at the area value), Touch of Death 0.70.
5. Damage per hit and casts: Outlaw 0.48-0.73 on every ability and Pistol Shot 9.2/min vs 19.8; Arms Mortal Strike 11.5/min vs
   19.3, Deep Wounds 0.27; Feral Ravage 0.33 / Ferocious Bite 0.60 low while Shred/Rake/Rip/Dreadful Wound 1.5-1.9 high.

Files: `readings.txt` (`an.py`), `windows.txt` (`window.py`), `tank-geometry.txt` (`geo_window.py`), `prehit-*.txt`,
`encounter-1.*`, `boot-check.txt`, `keystone-boon.check`, `keystone-boon-check.txt`.
