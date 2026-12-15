# Elemental Shaman Tempest and Stormkeeper (elemental-an)

Per pull numbers: `per-pull-summary.out` (from the `*-pullN.txt` telemetry, `--ref --players`). Pulls 1-3 base, 4-6 after the
Descending Skies / Tempest fix, 7-11 plus Awakening Storms and Voltaic Blaze, 12-16 plus Stormkeeper, 17-21 plus the
triggered-cast exclusion (the branch head). vNkX pulls carry the Stormbringer Elemental (Livla), YrXc pulls two Farseer
Elementals (no Tempest), Nek'zali pulls vNkX#3's Stormbringer Elemental (Shelnaemor).

## Causes (client data)

- 1264688 Descending Skies: SpellAuraOptions ProcTypeMask2=0x4 (cast successful), no class mask, no spell_proc row: the
  PROC_TRIGGER_SPELL of 454015 fired on every cast (Tempest 452201 itself, Lava Burst, Flame Shock, Flametongue Attack).
- 454015 Tempest override has no proc data: nothing removed a stack when Tempest was cast (it stayed up 100 %).
- 454009 Tempest (Stormbringer keystone): three DUMMY effects, no proc-capable effect, no script: the retail source
  (each Maelstrom spent rolls effect 0 / 100 percent, Enhancement each Maelstrom Weapon stack effect 1 / 100) never ran.
  Awakening Storms 455129 effect 2 is ADD_FLAT_MODIFIER_BY_SPELL_LABEL 5698 (+30), label 5698 is 454009: 0.60 % per Maelstrom.
  SimulationCraft midnight `trigger_tempest(resource_count)`: one draw per Maelstrom lost, effectN(1) Elemental, effectN(2) Enhancement.
- 455129 Awakening Storms effect 0 (PROC_TRIGGER_SPELL 454015, RPPM 133) procced from any damage for both specs; its
  tooltip gives the proc to Enhancement's Stormstrike only (SimulationCraft calls it from stormstrike_base_t::execute).
- 470057 Voltaic Blaze gave Elemental Maelstrom Weapon stacks (187881 up 92 %); its tooltip gives Elemental (343725) Maelstrom.
- 191634 Stormkeeper: DBErrors.log `Spell Id 191634 has DBC ProcFlags 0x10000 0x0, but it's of non-proc aura type`: no proc
  entry, so its -100 % cast time / +150 % damage modifiers were never spent; the buff lasted its full 15 s every cast (uptime
  45 % at 7 casts per pull). Now 10-29 %.

## Tempest per kill (casts, 454015 applications)

| side | Livla (vNkX ref: 3 casts) | Shelnaemor (vNkX#3 Nek'zali ref: 4 casts) |
|---|---|---|
| before (pulls 1, 2) | 53, 49 casts; 454015 38/min, 100 % up | - |
| head (pulls 17, 18 / 20, 21) | 6, 6 casts; 454015 7 per kill (454009 x5, Descending Skies x2) | 5, 6 casts; 6 per kill |

The remaining Livla excess over 3 is the client-data rate on more Maelstrom spent (Earth Shock 22 vs 18) and two
Ascendance casts the reference did not make (each Ascendance grants one Tempest through Descending Skies).

## Still off (ordered by damage)

- Lightning Bolt casts 38-60 per pull against the reference's 18 (Twin Fangs) and 31 (Nek'zali) with amount per cast
  within 10 %; Lava Burst 34-41 against 19-22. Not Stormkeeper (fixed, unchanged counts) and not Maelstrom Weapon (removed).
  Shelnaemor stays 1.50 of the reference; Livla 0.85-0.96.
- Earth Shock amount per cast 0.6-0.8 of the reference (102-132 k against 170 k).
- Farseer Chain Lightning casts 72-87 against 40-46 (YrXc), amount per cast within 10 %.
- Ascendance 2 casts per pull, the vNkX Stormbringer reference 0.
- The second Stormkeeper Lightning Bolt no longer gets the guaranteed Overload of spell_sha_mastery_elemental_overload
  (the stack spent at the cast removes the aura before the hit reads it).
