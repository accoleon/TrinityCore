# Feral Druid and Brewmaster Monk: mechanics and rotation rows against the +24 reference (offline)

Reference: retail run 26582959 (Warcraft Logs `Rq8vjW6TXLaMwYPA#1`). Ours: the `i1903df` archive (run 3, nine parties, md5
`65f3236b434b040ed7662206484366c1`) and the `i1903dg` archive (run 6, md5 `bd2efeee6ed3c62da0942129ae4f6cfd`), both
`bots-events-final.sqlite.zst` under the evidence archive. No fight was staged: every "after" value below is arithmetic or a
replay, not a measured kill.

## Where the gap is

`gaps.txt` (casts a minute by enemies struck, seconds lost between casts and the Energy at the next cast):

- Feral fills 79-91 percent of its global cooldowns at every pack size. The rest is mostly Energy (30-69 at the next cast on one
  enemy). At 7+ enemies the loss falls at 70+ Energy, so it is not starved there.
- Brewmaster fills 84-94 percent, with Energy above 70 at almost every lost second: never starved.
- Pack size is the larger part of the totals gap: 7+ enemies were struck in 142 of 6125 Feral seconds in `i1903df`. At 7+ enemies
  Feral still differs a minute, ours/reference: Primal Wrath 11.4/7.5, bites and Ravage 13.9/20.2, Rake 16.4/9.7, Swipe 7.2/18.3.
  The short Rip explains the Primal Wrath and bite figures.

## Feral spells

| spell | retail | ours before | change |
|---|---|---|---|
| Primal Wrath 285381 -> Rip 1079 | a fresh 5-point Rip ticks last at 9.60 s (`durations.txt`) | 7.68 s: Circle of Life and Death 400320 shortened effect 1 and Rip | the scale divides by Rip's modified duration: 9.6 s, 12.48 s inside the pandemic window |
| Exacerbating Wounds 1271839 | Rip and Rake tick 1.08 times as hard on an enemy with Dreadful Wound (`exacerbating.txt`) | 1.166: the core applied 441812's effect 2 and the script 8 percent more | the script's part is gone; without the talent 441812's effects 2 and 3 carry no amount. **This lowers our damage.** |
| Dreadful Wound 441812 | "If a Dreadful Wound benefiting from Tiger's Fury is re-applied, the new Dreadful Wound deals damage as if Tiger's Fury was active" | a refresh outside Tiger's Fury dropped the bonus | the bonus stays while the wound does |
| Frantic Frenzy 1244079 | the bleed ticks to 5.1-5.5 s after the last strike (SimulationCraft `DOT_REFRESH_DURATION`) | four ticks, the last at 4.69 s | a refresh keeps the next tick and runs the full duration from it |
| Ursol's Vortex 102793 | slows inside, pulls an enemy back the first time it leaves | area trigger 314 had no script | `at_dru_ursols_vortex`; no rotation row casts it |

## Feral: rows of the talent audit that need nothing

| spell | why |
|---|---|
| 441689 | labels 3340/3341 are Cat Form and Bear Form passives; the mask reaches Swipe and Shred |
| 441841 | label 2740 is Rampant Ferocity 391710 (triggered, the audit does not see it); effect 2 is Maul/Raze |
| 77493 | effect 2 is the tooltip's; labels 2403, 2740, 3245, 3345, 5977 are triggered bleeds or other builds |
| 137011, 462070, 1256992 | Swiftmend, Rejuvenation, Sunfire and other specs' spells; 1256992 is PvP |
| 300349 Feline Adept | Remove Corruption is cast in Cat Form: no Cat Form 768 cast follows one in 79 casts of `i1903df` run 3 |
| 1249752 | the Single Button Assistant's "Waiting for Energy" marker |
| 391881 | the script behind Apex Predator's Craving handles it |
| 400320 | effect 4 is the Primal Wrath modifier above; effects 5 and 6 undo the talent for Dreadful Wound |
| 449182 | effect 1 is Bear Form's passive |
| 1244632 | labels 5809, 5977, 3345 are triggered spells |
| 132469 | effect 0 is description data; 61391 does the work |

## Brewmaster spells

| spell | retail | ours before | change |
|---|---|---|---|
| Spirit of the Ox 400629 | Blackout Kick can summon a Healing Sphere (6 procs a minute, haste) | nothing | script and `spell_proc` row |
| Vivacious Vivification 388812 -> 392883 | the instant Vivify heals 20 percent more | only the cast time and cost | heal script on 116670 and 399491; the Brewmaster rows do not cast Vivify |
| Improved Touch of Death 322113 | any enemy under the monk's maximum health can be finished | only the monk's current target was marked | every such enemy fighting the monk in melee range is marked |

Rows that need nothing: 450615 is Shado-Pan's (the build is Master of Harmony); 1271105's labels are Ancient Teachings and Press the
Advantage, its Keg Smash part is in the script; 137023, 462087, 1256978, 1258153 name other specs' spells, and 1258153 effect 3
covers 245013's Stamina; 231602 is Invigorating Mists; 196736 is read through 228563; 388813 and 388917 are label modifiers the core
applies (Fortifying Brew recurs about every 90-110 s in `i1903dg`); 450448 is Chi-Ji's; 1265141's label is Empty Barrel, its reset is
scripted, and 1265138 lowers the next Keg Smash's cost through label 6109; 116844's area trigger is scripted.

## Rotation gates and rows

- `distance` in a rotation's enemy quantifier always read 0. `BotRotationMgr::ElementFactOf` answers it now. **Arms** (71) has a row
  that uses it (`first(nearby_enemies, distance <= 3 and ...)`, Execute): that row now requires melee reach.
- 103 Tiger's Fury waits when Incarnation/Berserk is 1-10 s away, and Incarnation/Berserk needs Tiger's Fury (SimulationCraft). The
  trinket goes in Incarnation/Berserk, or at once with more than 30 s left on it. The potion keeps its rule and moves behind them.
  `sim.txt` replays the rules over the archives' struck seconds: Incarnations inside Tiger's Fury go from 65 of 89 to 87 of 87, and
  from 60 of 68 to 67 of 67. **The replay's weighted value does not improve** (1.1884 to 1.1886, 1.1957 to 1.1941); its factors
  rank rules and are not a damage model. Tying the potion to Incarnation cost uses (33 to 28, 33 to 23), so it is not tied.
- 103 Primal Wrath counts every enemy in `nearby_enemies` (its own 10 yd). With the `distance` fix its old `<= 8` would have shrunk
  the count. The 4.5 s threshold stays: a 9.6 s Rip gives recasts about 8 s apart, the reference's are 8-11 s.
- 103 Rake before Swipe is unchanged: at 7+ enemies a Rake cast is worth 357-379k and a Swipe cast 153-208k (`percast.txt`). The
  reference Swipes more at 13-18 enemies.
- 268 Touch of Death moves ahead of the fillers: 0.07 casts a minute in `i1903dg` against 0.41 (`brew.txt`). It takes the victim
  or a marked enemy in melee reach. In `i1903df` 35 of 65 hits did not kill; below 15 percent health it now goes out only on a
  creature with 20 times the monk's health.
- 268 is otherwise unchanged. `i1903dg` against the reference a minute: Keg Smash 14.6/11.6, Purifying Brew 10.5/8.9, Black Ox Brew
  1.1/0.9, Celestial Infusion 3.2/2.6. Harmonic Surge (`surge.txt`): 9.2/10.5 triggers a minute, 2.9/5.9 enemies a trigger; the
  remaining gap is enemies struck.
- The two `dot_still_running` commits of `slice/i1903bd` are taken: the gate read only the cast's own aura, so Rake 1822 -> 155722
  and Thrash 106830 -> 405233 were not covered. `native/105_restoration.dsl` uses it; Feral's rows read 155722 directly.

## Not done

- Retail deals a partial last tick when a hasted bleed expires; the core deals none. That is a core change for every spec.
- After a refresh that keeps the tick timer, `AuraEffect::GetTotalTicks` can cap one tick too few at expiry (all pandemic bleeds).
- Bloodlust came 50-166 s after the first stand in several `i1903df` parties (`burst.txt`): the shaman or the guide's lust pull.

## Files

`ext.py` cuts an archive to `df.sqlite` / `dg.sqlite`; the other readers take that file and a run id. `sp.py` and `labels.py` dump
client data. The readers that open the reference need `uv run --with 'click>=8.5,<9'`. `talent-audit.txt` is the audit before the change, `talent-audit-after.txt` after it.
