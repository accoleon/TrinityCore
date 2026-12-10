# The Coiled Altar (DungeonEncounter 3429): raid finder timelines, Malacrass's wake, Axegrinders, boss reach

Slice `i1713`, raid finder wing 3319 (The Coiled Altar then Ula'tek), `Bot.Raid.PartiesPerWing = 3`; rosters
`wing2-c?.stage` are `i1385/run59-gear/wing1-sj.stage` under fresh suffixes, `release-c?.stage` release them. Three
rosters staged at once form three raids in three instances that pull at the same time.

## Retail (Warcraft Logs v2, raid finder)

- `wcl/coiledaltar.py` -> `wcl/coiledaltar.out`: 277 kills, median 213.9 s (126-329 s); the 10 kills nearest the median:
  stages at 0 / 58.9-73.7 / 131.5-148.7 (Intermission) / 169.9-186.7 s; raid damage done 377-517 M, all of it on the
  two bosses (Zul'jan 317 M median, Malacrass 149 M; no other enemy takes damage: the Axegrinders are never hit); the
  enemies' cast completion times per stage; damage taken by ability.
- `wcl/coiled_health_position.py`: Zul'jan 126.4-132.1 M (raid size 24-25), Malacrass 105.2-109.7 M; in the
  Intermission Zul'jan's maximum rises to 230 % and Malacrass's to 113 %, and the raid deals 126-193 M to Zul'jan
  (Ghastly Regeneration doubles it), so Stage Three opens with Zul'jan at 12-72 M against Malacrass's 80-85 M and the
  kill needs Malacrass's pool; Malacrass takes no damage for the first 8.2-8.6 s of Stage Two; the players' melee
  swings land 2.5-8.0 yd from Zul'jan and 1.8-6.1 yd from Malacrass (10th-90th percentile). Zul'jan stands at
  (1158.6-1160.5, 0.0), ours at (1156.3, -1): not changed.
- `wcl/coiled_sources.py`: per ability its source, hits and players; Zul'jan's melee 25-28 hits of 123-201 k, a swing
  every 1.8-2.2 s; no melee from Malacrass.

## Changes

1. `boss_coiled_altar` (raid finder only, `Map::IsLFR`): Stage One Toxic Deluge 2.4 s then 49.3 s later, Axegrinder
   14.1 s, Sever 23.5 s then +20 s then every 24.7 s, Venomfang 32.9 s, Guillotine 45.9 s; Stage Two: Malacrass stays
   dormant 8.2 s, then Dreadful Presence, Dread Bolt +10.3 s, Dreadmarch +14.2 s, Gloombomb +31.8 s, Soul Sever
   +45.9 s, Eternal Nightfall +78 s from the stage start; Stage Three Defilement 2.6 s, Toxic Deluge 4.6 s, Blighted
   Sever 31.7 s (each the retail completion time less the cast time). Other difficulties keep their timeline.
2. Axegrinders: not attackable, 60 s life, and they outlive Stage One (only the Coalesced Venoms are despawned).
3. `2026_12_10_05_world_venomous_abyss_coiled_altar_reach.sql`: `creature_model_info` for 142472 (Zul'jan, CombatReach
   4.0, 4.8 yd at scale 1.2, melee range 7.6 yd) and 142140 (Malacrass, 3.0, 5.8 yd); neither display had a row.
4. `bot_boss_event_cast` regenerated (event 24 `EVENT_MALACRASS_WAKES` -> Dreadful Presence).

The task's three Twin Fangs faults, checked here: positions within 2.5 yd of retail (not changed); no
`creature_model_info` (fixed, item 3); `BaseAttackTime` 0 on both bosses, yet Zul'jan's melee is retail-sized here
(24-34 hits a pull, up to 236 k, 17.6-23.3 k/s against 16.8 k/s retail), so not a fault for this encounter.

## Pulls (fresh rosters, organic raid finder runs)

| pull | code | roster | encounter | kill | Stage Two / Intermission / Stage Three start | Zul'jan at Stage Three | deaths |
|---|---|---|---|---|---|---|---|
| baseline | `bots` 04007b57b0 | ca | 1 | 234.2 s | 72.2 / 140.0 / 178.0 s | 118.4 M (39.0 %) | 0 |
| 1 | 5649aea682 | cb/cc/cd | 3 | 234.6 s | 66.8 / 141.1 / 179.1 s | 120.6 M | 0 |
| 2 | 5649aea682 | cb/cc/cd | 4 | 237.8 s | 68.9 / 145.3 / 183.3 s | 111.7 M | 0 |
| 3 | 5649aea682 | cb/cc/cd | 5 | 237.8 s | 67.8 / 144.4 / 182.4 s | 118.8 M | 0 |
| 4 | bf5363813c (final) | ce/cf/cg | 8 | 233.0 s | 65.4 / 139.8 / 177.8 s | 118.2 M | 0 |
| 5 | bf5363813c (final) | ce/cf/cg | 9 | 237.2 s | 67.8 / 141.9 / 179.9 s | 120.1 M | 0 |
| 6 | bf5363813c (final) | ce/cf/cg | 10 | 236.9 s | 71.0 / 149.4 / 187.4 s | 109.1 M | 0 |

Acceptance (pulls 4-6, the final code): median 236.9 s against the target 294 s, no wipes, no deaths: pass
(`acceptance.check` -> `acceptance.out`; pulls 1-3 -> `acceptance-fix1.out`). Reports: `baseline-3429.txt/json`,
`pull-3429-e*.txt/json` (`telemetry i1713 encounter N --wcl`); damage taken against retail: `taken-3429-*.txt`
(`wcl/taken_vs_retail.py`, which sums a spell's rows over every attacker and reads our melee spell 0 as Warcraft Logs'
1). Raid damage per second 1.91-1.95 M against the retail 1.77-2.42 M of the median kills; the raid is 0.93-0.95 of
the summed spec medians of its roster.

## What stands between the kill time and the retail median

Stages One and Two run at retail length (65-71 s and 74-78 s against 59-74 s and 69-77 s). Stage Three takes 49-57 s
against 27-44 s: the raid deals about 90-100 M to Zul'jan in the Intermission (Ghastly Regeneration heals him 212 M
over 35 s and he ends it at 109-121 M) against retail's 126-193 M, so he opens
Stage Three at 109-121 M, above Malacrass's 86.8 M, and the kill needs Zul'jan's pool. In the Intermission the bots
erase all 48 Soul Fragments (none reaches Zul'jan) and their damage on Zul'jan per 10 s is 1.2-1.5 times their
Stage One rate, against 2 in retail. Spec damage (item 1716): Devastation 0.29-0.35, Survival 0.31-0.34, Beast Mastery
0.50-0.58 (62 % active), Unholy 0.49-0.56 (63-69 % active), Marksmanship 0.62-0.71.

## Missing retail damage (not added)

Retail raid finder damage taken that no script here deals (k/s, median of 10 kills): Volatile Venom 1282288 (10.8),
Widow's Kiss 1283623 (10.3) and Widow's Touch 1283631 (3.5) after Guillotine, Twinfang Toxin 1300322 (9.9, on the tank
with Zul'jan's swings), Soul Sever 1312630 (9.6, periodic after Soul Sever), Guillotine 1283594 (9.3, 4 players),
Venomfang 1306906 (5.8, 4 players), Despair 1307009 (4.7, Manifestation of Dread), Corrupted Toxin 1298795 (4.6, the
Stage Three tank), Gloombomb 1310883 (3.9, 4 players). Coalesced Venom (162-236 against 110) and Spirit Erasure (142-161
against 124) run above retail, so the total taken (about 640 k/s) is near retail's 610 k/s. Malacrass still lands
16-23 swings of up to 3.8 k a pull (the core swings for every creature in `Creature::Update`), and Manifestation of
Dread melees 121-137 times where retail shows only Despair.
