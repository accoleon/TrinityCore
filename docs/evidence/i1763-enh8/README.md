# i1763-enh8: Enhancement in raid finder Nek'zali - Lightning Bolt while moving, Voltaic Blaze damage, electrocute share, Surging Totem placement

Slice i1763e8, `Bot.Raid.Enabled = 1`, `Logger.spells.dmgcalc=2,Server`; after the first build also `Bot.Rotation.Debug = 1`.
Raids staged from `docs/reference/wcl/3470-raid-finder-nekzali.stage`, two suffixes 25 s apart per build; each pair deleted
with its `teardown-*.stage` before the next restart. Retail: YrXcwT3CxzbGtPQg#1 (156.1 s), the Enhancement player (source 5).

| window | build | raids | encounters |
|---|---|---|---|
| before | 6b111ca0ff | a, b | 1, 2 |
| after1 | 2ebc54c6a8 (Voltaic Blaze 1259101, electrocute share, Surging Totem at the victim) | c, d | 5, 6 |
| after2 | 32d63b9e16 (+ the moving gate reads the modified cast time) | e, f | 7, 8 |

Encounters 3 and 4 are raids a/b wiping on The Twin Fangs after their Nek'zali kill (before the teardown); not measured.

Results (Enhancement k/s from `--ref`; casts per minute, idle and Tremor from `enh8-rates.py`; retail 164.7 k/s, Lightning
Bolt 10.0, Lava Lash 13.8, Stormstrike 11.5 per minute, Tremor 47 hits 10.8 k/s, 1259101 4.8 k/s, Intermission 78.7-87.0 s):

| pull | build | Enh k/s | LB/min | LL/min | SS/min | casts/min | idle s | Tremor hits, k/s | 1259101 k/s | electrocute/hit | kill s | Intermission s |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 (a) | before | 136.2 | 4.6 | 16.1 | 14.0 | 51.1 | 15.7 | 36, 4.8 | 0 | 0.37 | 197.4 | 84 |
| 2 (b) | before | 117.7 | 4.3 | 14.0 | 11.9 | 49.1 | 22.7 | 18, 1.8 | 0 | 0.41 | 196.8 | 81 |
| 5 (c) | after1 | 111.4 | 3.7 | 12.1 | 13.0 | 45.8 | 34.7 | 25, 2.7 | 3.4 | 0.50 | 193.7 | 75 |
| 6 (d) | after1 | 159.6 | 3.8 | 14.9 | 15.5 | 51.0 | 20.6 | 42, 5.1 | 3.8 | 0.51 | 204.8 | 77 |
| 7 (e) | after2 | 140.9 | 5.5 | 15.8 | 12.7 | 51.8 | 17.6 | 33, 3.7 | 4.0 | 0.46 | 198.0 | 86 |
| 8 (f) | after2 | 142.7 | 4.5 | 16.8 | 13.9 | 53.0 | 12.4 | 22, 2.3 | 3.5 | 0.48 | 185.7 | 73 |

After the moving-gate fix no `not_cast gate moving` row names Lightning Bolt (kill 5: 15 such rows); the idle rows left are
`no_rule_matched` (Maelstrom Weapon under 5 and every other rule on cooldown) and `out_of_range` while walking to a victim.
Lightning Bolt stays at 4.5-5.5 per minute: Lava Lash and Stormstrike (rules 16 and 17 of the SimulationCraft
single_totemic list, above Lightning Bolt) are cast 28.5-30.7 times a minute against retail's 25.3, and the retail player
casts Lightning Bolt at 10 Maelstrom Weapon ahead of them; the rotation keeps the SimulationCraft order.

Causes:
- Lightning Bolt in raids: `BotRotationMgrTick.cpp` moving gate read `SpellInfo::CalcCastTime()` without the caster's
  ChangeCastTime modifiers, so Lightning Bolt at 5+ Maelstrom Weapon (instant in the core) was refused whenever the bot
  moved (`not_cast gate moving spell 188196 line 134`, every idle window of kill 5). Lightning Bolt is the last rule of
  the SimulationCraft single_totemic list, so every global cooldown lost to movement came out of it: before, the bot cast
  49-51 rotation spells per minute against retail's 54.6, with 15.7-22.7 s of idle gaps per kill (after1 kill 5: 34.7 s).
- Voltaic Blaze 470057: nothing cast its Nature damage 1259101 (retail 15 hits, 4.8 k/s; ours 0).
- Storm Unleashed electrocute 1252431: its own coefficient (0.918 AP, half of 187874's) with its own modifiers came to
  0.37-0.41 of the Crash Lightning hit; 1252373 says `$s1% of its damage` (50). Now 0.50-0.51; retail's mean ratio is
  0.67 (the Warcraft Logs pairing of electrocutes to hits is in `enh8-rates.py`), not explained by the client data.
- Surging Totem 444995 (summoned at its target location) was cast with no target, so it stood where the bot was: kill 2's
  opener at 0.3 s gave 0 Tremors, its second and third 3 each. Now cast at the victim. A totem cast at an add stays there
  when the bot goes back to the boss (after1 kill 5 totem 3: 1 Tremor); retail moves it with 1221348 (Summon your Surging
  Totem nearby, cast 0.3 s after each 444995). Tremors per totem in reach: ours 12-14, retail 20/13/14.

Files:
- `enh8-rates.py` -> `*-rates.txt`: rotation casts per minute, active share, idle gaps, Tremor, 1259101, electrocute/hit.
- `tremor-per-totem.py` -> `*-tremor-per-totem.txt`: Surging Totem casts and the Tremor events in each totem's 25 s.
- `*-encounter-N-ref.{txt,json}`: `telemetry i1763e8 encounter N --ref [--json]`; `*-encounter-N-<bot>.json`: `--player <bot> --top 60 --json`.
- `teardown-{ab,cd,ef}.stage`: the `.bots delete` sets.
- Raw windows: RAW-WINDOWS.md.
