# i1903aa: Feral Druid talents left after i1903r, offline (item 1903)

Base: slice/i1903r 6ad29e6dbb3 rebased on bots (tip of the rebase cb4e3987a16). No staged fight: the combined five-spec staged run
measures this tip. Reference: Druid-Feral 1 of Warcraft Logs Rq8vjW6TXLaMwYPA#1 (`docs/reference/wcl/12825-dungeon-mythic-plus-den-of-nalorakk.json`,
its `cast_counts` and `player_buffs`).

`boot.check` (one boot of the slice tip) passes 6/6. `talent-audit-druid-feral.txt` is `tools/talent-audit/talent-audit --stage
docs/reference/wcl/12825-dungeon-mythic-plus-den-of-nalorakk.stage --bot feral --tc <slice tree> --server-log <slice Server.log>
--db <slice world DB>`. Without `--db` the tool reads the script rows from the live checkout's SQL, so the slice's own rows count as
missing.

## Talent table (i1903r -> now)

| talent | spell | i1903r | now |
|---|---|---|---|
| Unseen Predator r2 | 1263658 -> Unseen Predator's Craving 1263939 | not done (every SpellEffect value 0) | the value is a trait curve, not SpellEffect: TraitDefinitionEffectPoints 141808 -> curve 98734 (rank 1: 8, rank 2: 15), which `SpellEffectInfo::CalcValue` applies for a trait spell. `FeralTalents::GrantUnseenPredatorsCraving`: each Unseen Attack (bite proc and Stalking Predator) casts 1263939 with effects 0-2 = the talent's amount, 1 s per combo point, extending a running buff (SimulationCraft `unseen_predators_craving`, EXTEND). Reference uptime 97.6% |
| Predatory Swiftness | 16974 -> 69369 | not done | `spell_dru_predatory_swiftness`: finisher, effect 2 (20%) per combo point, one roll per cast |
| Aessina's Renewal | 474678 -> 474683 | dummy effects unread | `spell_dru_aessinas_renewal`: procs only on a hit over effect 1 (12%) of maximum health; the 30 s is the aura's proc recovery |
| Fount of Strength e2 | 441675 | not done | `spell_dru_frenzied_regeneration_fount_of_strength` on 22842: maximum health +10% while it lasts, health percent kept |
| Wildshape Mastery | 441678 -> 441685/441686/441688 | not done | `spell_dru_bear_form_wildshape_mastery` (Bear Form: 441686 on entering; 441685 with 80% of Bear Form's armor and 1178 Stamina bonus when Cat Form replaces it), `spell_dru_wildshape_mastery_bear` (10% of damage taken as 441688 over 8 s, carrying the rest), core `IsKeptInCatFormByWildshapeMastery` (SpellAuraEffects.cpp): Ironfur 192081 and Frenzied Regeneration 22842 stay on the Bear -> Cat change. Reference: 441685/441686 26 applications |
| Ashamane's Guidance | 391548 (SPELL_EFFECT_DUMMY on a passive: never runs) | not done | `spell_learn_spell` 391548 -> 1244546 (Incarnation cooldown -30 s), 391548 -> 391538 (Convoke modifiers) |
| Heart of the Wild | 1261867; Cat Form overrides it to 1261868 (Cat Form 768 effect 10, aura 332) | not done | 1261868 runs `spell_dru_feral_frenzy` (5 strikes of 274838); `spell_dru_feral_frenzy_strike` scales the hit and bleed by 1261867 effect 1 (1000%); 274838's target-less bleed copy gets `spell_dru_tooltip_bleed_copy`. Bear Form overrides it to 1261872 (core aura 133) |
| Pouncing Strikes | 390772 | Rake part only | `spell_dru_shred_pouncing_strikes`: Shred from stealth +effect 2 (60%) damage, double crit chance, +343232 combo point |
| labels 3345/5809/5977/3245 | | not checked | SpellLabel: 3345 = Dreadful Wound 441812 (and 451177), 5809 = Unseen Slash 1263890 / Unseen Swipe 1263908, 5977 = Unseen Slash bleed 1271863, 3245 = 439531. The core applies label modifiers to any spell with the label (`SpellInfo::IsAffectedBySpellMod`, SPELLMOD_LABEL_PCT), triggered ones included. Tear 391356 carries no label and its class mask (word 2 0x10000) none of Razor Claws': its tick is a share of Rip's tick with Rip's done bonuses, so it takes them through Rip. Frantic Frenzy 1244079 carries Razor Claws' mask word 2 0x40000000 |

## Rotation (`contrib/bots/rotations/native/103_feral.dsl`, regenerated into `2026_12_18_01_characters_bot_rotation_generated.sql`)

- Incarnation: Avatar of Ashamane 102543 on cooldown (reference 16 casts), Berserk 106951 only without it.
- Rip (one target) at 5.7 s left instead of 7.2 s: 30% of 19.2 s.
- Primal Wrath (2+ enemies within 8 yd of the target) at 5.7 s instead of 6.5 s, and also when an enemy within 8 yd has no Rip of the
  druid (`enemy_without_my_aura(1079, 8)`).
- Finisher rate: the shorter Rip window sends the combo points to Ferocious Bite; Unseen Predator's Craving, Frantic Frenzy and Tiger's
  Tenacity add damage/combo points. Not measured here.

## Still open (with reason)

- Feline Adept 300349: Soothe 2908 and Remove Corruption 2782 have no SpellShapeshift row, so they are cast in Cat Form already;
  Innervate 29166 (forms 2 and 31) is not, and is not in the reference's casts.
- Feline Grace 125972, Travel Form 159456 (+60% out-of-combat land Travel Form speed), Flight Form 276029 (text only): falling damage and
  travel speed outside combat; the bot travels by its own movement. Not done.
- Ursol's Vortex 102793, Typhoon 132469: effect 0 is an empty dummy (Typhoon's knockback is effect 1's trigger 61391; Ursol's Vortex's slow
  is area trigger 314); neither is in the reference's casts or the rotation.
- Swipe 213764: the Feral base spell, overridden by 106785 in Cat Form; the bot resolves the override (`GetCastSpellInfo`).
- Mastery: Razor Claws 77493 e2 (dummy 200), Waiting for Energy 1249752, Apex Predator's Craving 391881 e1, Tiger's Tenacity 391872 e0,
  Exacerbating Wounds 1271839 e0, Frantic Frenzy 1243807 e1: values/visuals read by the scripts of other spells or by none
  (SimulationCraft reads none of these effects).
- Modifier lines "matches no spell the player has" (Empowered Shapeshifting labels 3340 -> 48629, 3341 -> 21178; Bestial Strength
  Maul/Raze; Ursoc's Spirit Bear Form Stamina; Lacerating Claws, Circle of Life and Death, Razor Claws labels above; Feral Druid passives'
  masks of spells this build does not know): the modified spells are triggered or form passives the audit does not list; the core
  applies the modifiers.
- The four covenant passives 321076-321079 (out of scope); 137009/137011/462069/462070/1256992/197692 class and spec passives (PvP
  modifiers, labels and masks of spells not in this build).
