# i1903w: Well Fed from the dish's data; Skyfury read (item 1903)

Base: slice/i1903u (2 commits on bots 5c73111ea44). Stage: `den-key2.stage` (this directory). It is i1903u's stage with the dish
changed from Hearty Sun-Seared Lumifin 242755 (Critical Strike) to Hearty Royal Roast 242747 (primary stat). The
reference's 1285644 is a primary-stat and stamina Hearty Well Fed. One copy was staged. Each bot was read once with
`bots stats <bot>` after its prep.

## How retail decides the Well Fed buff (source: client DB2 plus SimulationCraft)

- A dish's item spell, for example Hearty Refreshment 1233759 or 1233767, does two things. Its effect 0 triggers the
  Food heal 1269920. Its effect 1 is a periodic trigger of Become Well Fed 1219179 every 10 s.
- Become Well Fed's effects 1-7 are dummy auras that hold the food amounts, scaled by level (coefficient times scaling
  class). Effect 1 is 0.3814 class -1, effect 2 is 0.1907 class -1, effect 3 is 0.3266 class -7, effect 4 is 0.1608
  class -7 and effect 6 is 0.7476 class -1.
- Every Midnight Well Fed aura (Well Fed and Hearty Well Fed, 95 spells) uses one template. Effect 0 is a dummy aura
  that names 1219179. Effect 8 is MOD_RATING, and its mask is the buff's rating. Effect 9 is MOD_STAT stamina (misc 2).
  Effect 10 is MOD_STAT primary (misc -2). None of these carry an amount: the server supplies it.
- The client data does not say which buff a dish gives. The dish's tooltip (Spell.db2 Description) states the amount
  per stat as a Become Well Fed effect times the dish's coefficient, for example `${$1219179s4*.9} Critical Strike`,
  `$1219179s2 primary stat` or `${$1219179s4*1} of your highest secondary stat`. SimulationCraft
  (`engine/player/unique_gear_midnight.cpp`, `food_coeff_spell_id = 1219179`) uses the same effects and coefficients,
  hard-coded per dish. It reads `effectN(4)` for one secondary stat, `effectN(5)` for each stat of a two-stat dish and
  `effectN(2|3)` for primary. Cached at `$RUNTIME_ROOT/cache/i1903w-simc/consumable.cpp`; research findings are in
  `$RUNTIME_ROOT/research/20261220T050745Z-world-of-warcraft-midnight-12-0-food-buf/findings.md`.
- A Hearty dish's buff persists through death. Hearty Royal Roast 242747 (spell 1233767) gives `$1219179s2`, which is
  +50 primary stat at level 90.

## Implementation

- `contrib/bots/gen_well_fed.py` reads the client DB2 and writes `sql/updates/world/master/2026_12_19_11_world_well_fed.sql`.
  The file creates the table `spell_well_fed` (EatSpell, Stat, BuffSpell, SourceEffect, Coefficient, Choice): 105 rows
  for 69 dishes.
  - The buff for each dish is the lowest-id Well Fed aura whose rating mask has exactly the dish's ratings and whose
    "persists through death" flag matches the dish's.
  - A "highest secondary stat" dish gets one row per rating with Choice 1.
- `spell_gen_become_well_fed` reads the table once. For each stat it computes amount = this spell's effect value times
  the coefficient. It casts the buff with BASE_POINT8 set to the rating, BASE_POINT9 to stamina and BASE_POINT10 to
  primary stat. It matches no names.
- The bot's Well Fed test (`HasWellFedAura`) now looks for an aura whose effect 0 names 1219179. The name match is gone.
- `UsePrePullConsumables` waits while an eating aura (a periodic trigger of 1219179) is up. This guard is built but has
  not been run, because the run scope allows one staged read.

## Stats at prep (copy 1, `bots stats`, auras listed per bot)

| bot | AP / SP now | i1903u | reference | now / ref | Well Fed | Void-Touched | flask | Battle Shout | Mark of the Wild | Skyfury |
|---|---|---|---|---|---|---|---|---|---|---|
| Outlaw Saedragliax | 3807 | 3751 | 4080 | 0.93 | 1233713 +50 primary | +25 | 1235057 | yes | yes | no |
| Brewmaster Viadok | 5045 | 4666 | 5733 | 0.88 | 1233713 +50 | +25 | 1235057 | yes | yes | no |
| Feral Tuflashor | 3569 | 3642 | 4028 | 0.89 | **none**: eating interrupted | +25 | 1235108 | yes | yes | no |
| Arms Tretrarreis | 4258 | 4277 | 4657 | 0.91 | 1233713 +50 | +25 | 1235110 | yes | yes | no |
| Restoration Kukokarn SP | 3754 | 3699 | 3911 | 0.96 | **none**: eating interrupted | +25 | 1235057 | yes | yes | no |

Hearty Royal Roast's tooltip gives no stamina, so effect 9 is 0. The reference's 1285644 also carries stamina: our buff
id is 1233713, and the primary stat is the same.

## Why two bots have no food (telemetry `event`, Items/consumable and Combat/rotation)

- Tuflashor ate at t=…240424 (1233767). Its flask came at …245432. At …248876 a rotation `stand` event fired (spell
  1126 Mark of the Wild, stand_before 1), 8.4 s into the eat. That is before the 10 s Become Well Fed tick.
- Kukokarn ate at …245441, took its flask at …250441, then stood at …251638 to cast Water Shield 52127. That is 6.2 s
  into the eat.
- `BotAI::NoteCastPrepared` (BotAIFacing.cpp:~818) stands a seated bot for any non-sitting cast. An out-of-combat
  rotation buff therefore ends the eat before it pays out. The new guard stops only the next consumable. The rotation's
  buff casts still interrupt the eat (Next 1).

## Skyfury

- Kukokarn knows the spell and casts it. Telemetry shows `Combat/rotation/cast_verified` spell 462854 at t=…254514,
  target Kukokarn, aura true.
- At the read, minutes later, no member had 462854, Kukokarn included. Kukokarn never recast it.
- Mark of the Wild uses the same targeting (ImplicitTarget 118 TARGET_UNIT_TARGET_ALLY_OR_RAID, radius index 12, plus a
  REMOVE_AURA_2 on a highlight spell), and it reached all five bots and stayed up.
- So the cause is not HasSpell and not the raid-buff prep. Either the aura is removed after it lands, or it never
  reaches the other members. Not fixed (Next 2).

## Next

1. Eating: the rotation stands an eating bot. Hold the non-combat rotation casts that need standing while the bot has a
   1219179 eating aura with less than 10 s seated (`NoteCastPrepared` stands it), or let prep finish the buffs before
   eating.
2. Skyfury: find what removes 462854 after a verified cast.
   - In a staged party, read `bots stats` on the caster right after its cast_verified line, then 1 and 5 minutes later.
   - Check the targets of the aura 318 (SPELL_AURA_MASTERY) application with TARGET_UNIT_TARGET_ALLY_OR_RAID.
   - Check `spell_sha_skyfury` and any remove path: a spell_linked_spell row, 1271904, or the stack/group rules against
     another class buff.
3. Remaining AP gap (7-12 %): see i1903u Next 3 (the gear table's primary stat and the reference's trinket procs). Food
   adds +50 primary stat and the rune +25.
4. No archive: the telemetry file is an intermediate (copy 1 only, no boss fight).
