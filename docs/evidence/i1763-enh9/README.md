# i1763-enh9: Enhancement priority from the Totemic guides, Surging Totem recall

Slice i1763e9, `Bot.Raid.Enabled = 1`. Raids staged from `docs/reference/wcl/3470-raid-finder-nekzali.stage`, two suffixes 25 s apart
per build, deleted with `teardown-*.stage` before the next restart. Retail: YrXcwT3CxzbGtPQg#1 Enhancement player, 164.7 k/s,
Lightning Bolt 10.0/min, Lava Lash 13.8, Stormstrike 11.5, Crash Lightning 8.1, Tremor 47 hits 10.8 k/s, Intermission 78.7-87.0 s.

Sources (the order the user ranked): `totemic-sources.md` (Wowhead, Icy Veins and Method Totemic text with hover notes; Wowhead is
primary), `icy-veins-totemic.txt` (the filtered Icy Veins list). `wowhead-totemic-research-findings.md` is the `tools/research`
fetch: Wowhead's page returned only a title, so it gave SimulationCraft lists only (findings
`/home/accoleon/wowmidnight-runtime/research/20261213T194547Z-wowhead-totemic-enhancement-shaman-raid/findings.md`).
Differences, followed per Wowhead: Sundering sits after the Hot Hand Lava Lash for one target (Icy Veins: before; Method: right after
Doom Winds); with two or more enemies it sits before. Method calls Voltaic Blaze mainly a filler; Wowhead and Icy Veins cast it on cooldown.

## Rule order (native 263)
Before (SimulationCraft single_totemic): Wind Shear, Astral Shift, Voltaic Blaze (Flame Shock <= 6 s), Flame Shock, weapon imbues,
Surging Totem, Doom Winds, Sundering, Lava Lash (Hot Hand/Whirling Fire), Crash Lightning, Primordial Storm at 10, Stormstrike in
Doom Winds, Lightning Bolt at 9 with Hot Hand (Elemental Tempo), Lava Lash, Stormstrike, Voltaic Blaze, Crash Lightning,
Lightning Bolt at 5+, Flame Shock.
After (Wowhead Totemic): ..., Voltaic Blaze on cooldown, Flame Shock, imbues, Surging Totem, Surging Totem recall (1221348),
[2+ enemies: Sundering, Doom Winds], Lava Lash (Hot Hand/Whirling Fire), Sundering, Doom Winds, Primordial Storm at 10 (5 when its
window ends), Crash Lightning, Stormstrike in Doom Winds, [2+ enemies: Chain Lightning at 10 or 5+ with Elemental Tempo / Hot Hand
extension], Lightning Bolt at 10 (or 5+ with Elemental Tempo / Hot Hand extension), Lava Lash, Stormstrike, [2+: Chain Lightning 5+],
Lightning Bolt at 5+, Flame Shock. Ascendance and Windstrike are not in the Totemic lists (Ascendance off) and are not cast.
Opener steps the bot cannot run: the pre-cast Crash Lightning and the pre-pot Potion of Recklessness (no pre-pull hook in the
rotation; the rotation runs in combat). The rest follows from the rule order (Voltaic Blaze, Surging Totem, Sundering, Lava Lash, Doom
Winds, Primordial Storm, Lava Lash, Crash Lightning).

## C++
- `own_summon_distance(entry)` gate (BotRotationMgr.cpp): yards from the bot's own live summon of that creature entry to its victim,
  -1 with none.
- Surging Totem 444995 now applies its override aura 1221347 (24 s, 444995 -> 1221348; nothing applied it before, so the button
  never became 1221348), and 1221348 has a script (`spell_sha_surging_totem_recall`, world migration 2026_12_13_06) that moves the
  standing totem to the spell's target. The rule `cast 444995 victim` when `own_summon_distance(225409) > 7` (Tremor radius 8 yd,
  DB2 455622) resolves to 1221348 through the override (6 s cooldown).

## Results (k/s from `telemetry encounter N --ref`; rates from `enh8-rates.py`)
| enc | build | Enh k/s | LB | LL | SS | CL | casts/min | idle s | Tremor hits, k/s | Intermission | kill |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | Icy Veins list | 137.7 | 5.8 | 12.8 | 11.0 | 8.2 | 49.5 | 22.9 | 31, 4.9 | 0:42-2:11 | 3:16 |
| 2 | Icy Veins list | see iv-encounter-2-ref.txt | 6.1 | 15.8 | 10.9 | 8.8 | 52.8 | 12.7 | 15, 1.4 | | 3:17 |
| 3 | Icy Veins, recall rule inert | 147.2 | 6.8 | 15.8 | 11.0 | 9.3 | 54.4 | 8.1 | 58, 5.9 | 1:13-2:28 | 3:32 |
| 4 | same | 141.3 | 6.9 | 16.6 | 8.4 | 8.1 | 51.8 | 16.4 | 37, 4.6 | 0:50-2:05 | 3:19 |
| 5 | Wowhead list, recall rule inert | 133.2 | 5.1 | 12.8 | 7.5 | 9.3 | 46.2 | 39.2 | 48, 4.9 | | 3:44 |
| 6 | same | 143.4 | 6.2 | 14.4 | 9.7 | 8.2 | 50.1 | 22.8 | 51, 6.7 | 2:13 end | 3:23 |
| 7 | final (Wowhead + working recall) | 149.3 | 6.8 | 17.4 | 10.6 | 7.4 | 52.8 | 14.3 | 36, 4.3 | 0:54-2:06 | 3:13 |
| 8 | final | 131.1 | 6.4 | 13.3 | 9.7 | 7.8 | 48.6 | 29.2 | 43, 4.9 | 1:12-2:31 | 3:36 |
Before (i1763-enh8 after2): 140.9 / 142.7 k/s, Lightning Bolt 5.5 / 4.5, Tremor 33 / 22 hits, 3.7 / 2.3 k/s.
Final median Enhancement 140.2 k/s (retail 164.7); Lightning Bolt 6.6/min (retail 10.0); Tremor hits 36-43 (retail 47) but 4.3-4.9 k/s
(retail 10.8: per-hit damage is 0.65 of retail's, not a placement defect).
Recalls: 22 and 18 events with spell 1221348 in encounters 7 and 8 (6.8 and 5.0 per minute; retail ~1.2 per minute plus one after each
summon). The first two builds' recall rule cast nothing (0 events: the override aura was never applied, and a rule naming 1221348
is refused because the bot does not know it).
Not done: Maelstrom Weapon spend/stack tables per kill (the `Combat.rotation` rows are in the archived sqlite; not tabulated), Ascendance
opener, the pre-pull Crash Lightning / potion, per-spec Intermission figures beyond the table.

## Recall narrowing (second pass)
Correction: the recall counts in the table above (22, 18) were all of the bot's 1221348 events in the sqlite, not the pull's; within the
pull window encounters 7 and 8 have 14 and 15 recalls (4.3 and 4.2 per minute).
Gate `own_summon_enemies(entry, yards)` (hostile in-combat units within the yards of the bot's own summon, -1 with none) and
`victim_distance <= 5` added to the recall rule. Encounters 11, 12 (gate without the melee condition; enc 12 had a 64.7 s idle gap, 97.8 k/s):
14 and 12 recalls in the pull window; encounters 14, 15 (final): 12 and 12 recalls (3.8 and 3.7 per minute), Lightning Bolt 6.9 and 5.5,
Tremor 35 hits 4.6 k/s and 40 hits 5.3 k/s, Enhancement 130.3 and 146.6 k/s, Intermission 0:48-2:00 (72 s) and 0:52-2:05 (73 s).
Recall times of encounter 14: 36,42,49,55 / 100,107,113,119 / 161,167,173,180 s, summons (444995) at 36, 100, 161 s: the first recall
is at the summon second (retail: 0.3 s after each summon), then three more at the 6 s cooldown while the totem stays.
Debug log of the recall script (removed afterwards): the target is a destination beside the shaman (unit=false, dest=true; the totem moved 2-3 yd to
the shaman's side) and in one case `NearTeleportTo` left the totem where it was. The remaining repeats are not explained: the totem stands
beside the bot, the bot is within 5 yd of the victim, yet `own_summon_distance(225409) > 7` and no enemy within 8 yd of the totem held 3 times per totem.
Raids g, h, i, j (encounters 9, 10 re-engaged after 7, 8) were torn down by `teardown-{gh,ij}.stage`; the worldserver restart for the narrowed
gate ran with raids g and h still existing (not in combat, their kills finished).

## Recall cause (third pass)
Cause: step 8 (`cast 444995 victim`, gated `not own_aura_up(444995)`, which is never true for a spell) resolves to the recall 1221348
while the override aura 1221347 stands, so after each summon it recast the recall every 6 s (4 per totem) at distance 0 from the victim.
The debug log (totem-victim GetDistance 0.0 in most recall rows) showed it; the `own_summon_enemies` grid radius was not the cause.
Fix: step 8 has `not has_aura(1221347)`; the recall rule needs `own_summon_distance > 12` and the enemy count visits the grid with range + 20 yd.
Final build, encounters 18, 19 (raids p, q): recalls in the pull window 1 (at 109 s) and 2 (at 2 and 126 s), 0.3 and 0.6 per minute;
Lightning Bolt 7.8 and 6.4 per minute; Tremor 32 hits 4.3 k/s and 40 hits 5.5 k/s; Enhancement 134.2 and 139.8 k/s; Intermission 0:48-2:05 (77 s)
and 0:52-2:03 (71 s); kills 3:03 and 3:16; Surging Totem 1.0 and 0.9 per minute.
