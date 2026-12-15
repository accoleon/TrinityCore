# Elemental Shaman cast rate, Stormkeeper Overload, Ascendance, Earth Shock, Purging Flames (elemental-ao)

Pulls: `before-pull{2,3,5,6}` vNkX (Stormbringer Livla), `before-pull{4,7}` YrXc (Farseer Kicharr, Vlotriak), base
dd85b340dc; `after-pull{11,13}` vNkX, `after-pull12` YrXc, `after-pull{14,15}` Nek'zali (vNkX#3 Shelnaemor), branch
6604a2836f. Encounters 1 and 8-10 are wipes of bot sets that resumed at a restart after `.bots logout` (not measured).
`per-pull-summary.out` (from `tools/per_pull_summary.py`): casts per minute (ours over our kill, the reference over its
kill), amount per cast and k/s per ability. `per-hit-proof.out`: per Livla pull, hits of the Overloads, Lava Burst and
Earth Shock from the event log, inside the encounter window.

## Cast rate (defect 1)

- Casts per minute, Livla against the vNkX reference: Lightning Bolt 9.8-12.7 / 6.74, Lava Burst 10.7-12.2 / 8.24,
  Earth Shock 6.0-7.0 / 6.74, Voltaic Blaze 3.1-4.2 / 5.24. Counts are 1.7-2x because our kill is 193-203 s against 160 s.
- No cast-time or GCD defect: Lava Burst `face_hold` cast_ms 1770 (2000 ms / 1.13 haste), 1362 under Time Warp
  (spell haste mult 0.6810 in `.bots stats`); `active_ms` 161.3 s for 133 casts = 1.21 s per cast, the hasted GCD mix
  (40 s of Time Warp at 1.02 s, the rest at 1.33 s).
- The reference player is not GCD-bound: first cast at 16.8 s, Ghost Wolf 9.6 % uptime, casts 1.5-1.9 s apart where its
  GCD is 1.37 s: 80 casts in 160 s (30/min) against our 37/min at continuous casting.
- Overloads are not counted as casts on either side (telemetry folds `... Overload` into the parent's amount; the casts
  column counts 188196/51505 only). The reference's per cast is higher because its Lava Burst hits a second Flame
  Shocked target (285452 35 hits for 22 casts) - Purging Flames, below - and its Stormkeeper Overloads carry
  Stormkeeper's damage.
- Lava Surge 5.1/min against 3.37/min: Flame Shock ticks 292 (both bosses, 201 s) against the reference's 194 (160 s);
  procs per tick 5.8 % against 4.6 % (9 events). Not a defect.

## Stormkeeper (defect 2)

- Retail (vNkX#1 Elemental, `wcl-ref events --ability 188196,45284,191634`): 13 Stormkeeper Lightning Bolts, 10 with an
  Overload (24.2, 29.5, 59.4, 61.0, 70.8, 93.9, 101.1, 154.4, 156.8, 158.3), none after 69.4, 123.1, 132.0; plain bolts
  overload 3 of 5. Stormkeeper's tooltip gives the guaranteed Overload to Chain Lightning only.
- Retail Stormkeeper bolt Overloads are 46-50 k (crit) / 15.5-16.1 k (no crit) against plain Overloads 6.3 k / 19-20 k:
  the Overload carries Stormkeeper's +150 % (effect 1). Ours before: no Overload above 26 k.
- Fix: `spell_sha_stormkeeper_empowered` (188196, 188443) records at OnCast, before the cast-phase proc of spell_proc
  191634 spends the stack, whether the Stormkeeper aura is in `m_appliedMods` and its effect 1 amount;
  `spell_sha_mastery_elemental_overload::HandleProc` reads it through `Spell::GetScript` (never the aura): Chain
  Lightning overloads at 100 %, a Lightning Bolt rolls the mastery and its Overload gets `ShamanStormkeeperOverload`
  (applied in `spell_sha_mastery_elemental_overload_proc`). After: 3 and 6 Overloads at 48-64 k per pull.

## Ascendance (defect 3)

- The vNkX Elemental's talents (Livla's trait entries) take Ascendance 114050 and First Ascendant 462440 (120 s cooldown).
  `wcl-ref casts 3421 --ability 114050 --kills 10`: 9 Elementals in 5 of the 10 ranked kills cast it, median 0.51/min
  (0.19-0.60). Ours 2 per 200 s pull = 0.60/min. The vNkX player holding it is that player's choice; no change.

## Earth Shock (defect 4)

- Inferno Arc 1259047 (+10 % against a Flame Shocked target) was bound only to Lightning Bolt, Chain Lightning, Elemental
  Blast and their Overloads; its tooltip names Earth Shock, Earthquake and Tempest too. Earth Shock non-crit
  68-70 k before, 76-77 k after; the reference's 74-85 k.
- Left: the reference's Earth Shock amount (3.07 M) is 0.32 M above its 18 hits (2.75 M): Mountains Will Fall 381726
  Earth Shock Overloads at 50 %. The client's Earth Shock Overload 252143 carries no coefficient; not built.
  Our Earth Shock crit rate is 14-44 % per pull against the reference's 9/18.

## Purging Flames (found on the way, Lava Burst per cast)

- 1259491 "next Lava Burst also fires at 5 additional targets with your Flame Shock at 80 % effectiveness": nothing cast
  it. `spell_sha_lava_burst::FirePurgingFlames` (OnCast) casts 285452 at up to the talent's effect 2 count of other
  enemies with the shaman's Flame Shock, nearest first, with `ShamanCastEffectiveness` 80 (read in
  `spell_sha_ascendance_lava_burst_damage`). After: 10 and 15 hits at 45-52 k per pull (retail: 13 second-target hits
  at 50-67 k). Lava Burst per cast 86-92 k -> 104-109 k, k/s 15.4-18.5 -> 20.0-21.0 (reference 18.8).

## Nek'zali (defect 5)

- Shelnaemor 72.4 / 72.0 k/s against 53.0 (1.37, 1.36); i1712an's base 79.6-81.4 (1.50-1.54). Casts per minute Lightning
  Bolt 20.5 / 13.2, Lava Burst 14.0 / 8.1, Elemental Blast 4.5-5.5 / 2.6: the same continuous casting against a
  reference player who moves.
