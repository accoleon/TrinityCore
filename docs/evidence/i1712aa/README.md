# Item 1712: damage potions on The Twin Fangs (3421) and Nek'zali (3470), raid finder

Slice `i1712aa` on the bots tip 88c294ff6d.

## Mechanism

- `BotConsumables::Category::DamagePotion` (`use_item damage_potion`, `carries(damage_potion)`): a consumable potion (subclass 1)
  whose on-use spell is a timed SPELL_AURA_MOD_STAT / SPELL_AURA_MOD_RATING buff and heals or restores nothing. `Use()` waits
  while the bot casts or channels.
- `_shared/trinkets.dsl`: `when in_combat and boss_fight and carries(damage_potion) > 0 -> use_item damage_potion`, ahead of
  `use_trinket`; 53 native rotation rows recompiled (migration `2026_12_15_08`). Voidspark rows do not include trinkets.dsl.
- The potion category (SpellCategory 4, `Item - Combat Cons. (Potion)`, 300 s, flag 0x20 ResetCooldownUponEndingEncounter)
  allows a second potion 300 s after the first; every pull here is shorter (122-283 s in the six references, 137-215 s ours),
  and every reference player drinks at most one per pull, so no bot drinks a second in a pull.
- Potion of Recklessness 1236994 had no script: all four rating gains (eff 1-4, +1585) and all four losses (eff 5-8, -213)
  applied, about four times the tooltip. `spell_item_potion_of_recklessness` keeps the gain of the highest rating and the loss
  of the lowest (`recklessness-aura.txt`). Light's Potential 1236616: SPELL_AURA_MOD_STAT misc -2 (primary stat), +593 on a
  Retribution paladin, applied by the core as is.

## Staging

`compose.py` composes one stage file of five raids (three Twin Fangs: vNkX#1 twice, YrXc#6 once; two Nek'zali YrXc#1) from
the stored references, each bot given the potion its reference player drank (cast_counts). Item 241289 (Recklessness) and
241309 (Light's Potential); wave0 used 241288 / 241308 (the other crafting quality, item level 295; the server has their
ItemEffect, the client DB2 does not). Every wave was staged, run, measured and logged out before the next restart.

| side | binary / rows | stage | Twin Fangs | Nek'zali |
|---|---|---|---|---|
| before | base 88c294ff6d sources + base rows (a temporary migration, since dropped) | `before.stage` (potions carried) | 12, 13, 14 | 15, 16 |
| afterB | branch HEAD with the Recklessness script | `afterB.stage` | 18, 19, 20 | 21, 22 |
| afterA | branch without the script | `afterA.stage` | 6, 7, 8 | 9, 10 |
| after0 | branch without the script, 241288/241308 | (afterA with suffix q*) | 1, 2, 3 | 4, 5 |

Encounters 11, 17 and the Twin Fangs pull after 22: a Nek'zali raid that walked on to Twin Fangs, wiped by the logout; not counted.

## Files

`potions.txt` (every potion use, seconds after the encounter opened, and its aura uptime), `windows-twinfangs.txt`,
`windows-nekzali.txt` (damage per window per potion bot and raid), `potion-bots-twinfangs.txt`, `summary.txt` (kill time,
raid damage against the reference, deaths, damage per spec per side), `recklessness-aura.txt`; per pull the telemetry
`encounter N --ref` output and its `--json` under `before/`, `afterB/`, `waveA/`, `wave0/`.
