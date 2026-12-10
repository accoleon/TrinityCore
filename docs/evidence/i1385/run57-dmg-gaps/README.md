# Run 57: Fury, strike_hazard, Elemental and Windwalker damage gaps (slice slice-i1385-r57)

`bots.conf`: `Bot.Raid.Enabled = 1`, `Bot.Raid.DungeonId = "3316"`, `Bot.Debug.SpellHits = 1`, `Bot.Debug.CombatMetrics = 1`.
Dummy stage `dummy.stage` (run 55 `fury.stage` Fury bots, run 55 Affliction warlocks all on 850249 so the other Raider's
Training Dummies stay undotted and out of combat, run 54 Windwalker and Elemental). Raid stage `wing1-kz.stage` (run 51
`wing1-vb` under suffix kz, Champion bonuses stepped to Hero by run 42's `hero()`). Windows: `dummy-before-window1.txt`
(binary c194646875), `dummy-after-window1.txt` (56b766bc47), `before-after-summary.txt` (`scripts/summ.py`).

## Causes and fixes

| defect | cause | fix |
|---|---|---|
| Fury never casts Execute 5308 | the Fury trees grant Sudden Death 29725, whose buff is 52437 (`spell_warr_sudden_death`; SimulationCraft `sudden_death_buff` 52437); the rotation gated Execute on 280776, which nothing applies | `72_fury.dsl`: Execute on `has_aura(52437)`. After: 12-13 Executes per 180 s (0 before), 280849 + 163558 5.5% / 5.1% (retail 6.5%) |
| Imminent Demise 444769, Unrelenting Onslaught 444780, Reap the Storm 446005 (Slayer) had no script | dummy auras | `spell_warr_slayers_dominance`: every EFFECT_0 (3) Slayer's Strikes grant 52437; `spell_warr_sudden_death_spent` (52437 AfterProc): 445606 stack, Reap the Storm at the EFFECT_1 chance, Bladestorm charge recovery -EFFECT_0 s per Executioner stack. After: Reap the Storm 13 hits, 4.9% / 5.3% (retail 5.5%) |
| Fury rage | `fury-rage-gains-bot.txt` against `wcl-72-rage-gains.txt` (Resources table, auto attacks excluded): bot 600 -> 640-720 rage/min outside auto attacks (Execute now 117-121/min), retail 876-930/min (Execute 237-330/min, Crushing Blow 245/min, Bladestorm 84/min) | the Execute share of the gap closed; the rest is open (below) |
| strike_hazard refused Dark Harvest 1257052 / Darkglare 205180 | the gate counted every creature within the spell data's 100 yd enemy area | `BotDungeonMgr::AreaSelects`: a never-prepared `Spell` loads the spell's (and its trigger's) scripts and runs their `OnObjectAreaTargetSelect` filter on the candidate; `strike_hazard` and `AreaOpenAllowed` (rotation and pet) skip a creature the filter drops. `spell_warl_summon_darkglare_afflicted`: 205180 EFFECT_1 (100 yd enemy area dummy) keeps only the caster's afflicted enemies. After: 0 refusals (Joelka, Joelkb 1 each before) |

## Open

- Fury Rampage 16-16.7/min after (14-15 before), retail 27.4/min; `SPELL_FAILED_NO_POWER x36` unchanged. Found, not changed:
  War Machine 262231's three aura 213 effects (Arms 10, Fury 20, Protection 50) all apply in `Unit::RewardRage` (80% for every
  spec; tooltip `$?c1[$s2]?$c2[$s3][$s4]`), and Recklessness's "all Rage generation +50%" (aura 213) reaches only auto attacks,
  not energizes (SimulationCraft `warrior_t::resource_gain`). Retail auto-attack rage is not in the Resources table, so the net of
  those two is not measured. Bladestorm is still 2 casts per 180 s (rule gated on Recklessness, SimulationCraft's).
- Elemental: on the dummy Elemental Blast is 24-31% (retail 32.7%) at 18-20 casts per 180 s (retail 7.4/min); per cast the bot
  deals 4.1x a Lightning Bolt (240k vs 62k with overloads), retail 6.0x (670k vs 112k). Retail Elemental Blast has 3.3 hits per
  cast and Lightning Bolt 2.3 (`wcl-262-casts.txt`), the bot 1.35 and 1.9: the missing damage is Elemental Blast's extra hits.
- Windwalker: Fists of Fury 13-15 casts per 180 s (4.5/min) against retail 8.2/min; Blackout Kick 34-44 (11-15/min) against
  7.4/min; Rising Sun Kick on rate. `wcl-269-casts.txt`.

## Raid finder pull (`pull-encounter-1.txt|json`, binary 56b766bc47, roster `wing1-kz.stage`)

Kill 239.3 s (target 235 s; recent kills 241.8-265.5 s), no deaths. Fury Hrwarrkz vs_ref 1.59, Elemental Argyllkz 0.58,
Windwalker Anderskz 0.54, Affliction Joelkz / Yveskz 0.80 / 0.79. Staging note: the run 51 roster's Fury Hrwarrkz carries a
one-hander and a shield (slot 16 item 237831, InventoryType 14), as run 55 found on the dummy; the roster was used unchanged.
