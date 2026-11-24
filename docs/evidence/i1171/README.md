# Item 1171: Holy Paladin Hammer of Wrath 1241413
- Fix: spell_pal_hammer_of_wrath_wings applies override 1241410 for Retribution and Holy; spell_pal_hammer_of_wrath_override (1241410) sets effect 2 (275773 -> 24275) to effect 0's 1241413 outside Retribution. `bots aura Qholya 1241410` read: effects 0=1241413 1=24275 2=1241413 3=1279408.
- Rotation: characters migration 2026_11_23_05 (native 65, dead cast 24275 row removed).
- p-2: three Holy Paladins, Avenging Wrath through `bots cast <bot> 31884 self 100`, Infusion of Light `bots aura <bot> 54149 add`, 3 Frenzied Berserker per tank, tank hurt 3%/s 12 s. acceptance.check passes on this boot. Zero 24275 casts; Judgment 275773 cast after the override was removed (line 83, 91, 234, 255, 265 of the window).
- 1241413 with 54149 up: p-2 line 139-146 (Qholyc cast hp 4, consumed, 54149 +1, 387812 amount 1250 of 250000); Qholyb cast hp 3 -> consumed at hp 4 -> 387812 at hp 5 (1241413 +1, Infusion +1).
- 387812 effect 137 (ENERGIZE_PCT): the DEBUGTEMP1171 "revelations amount 0" line is GetEffectValue of the integer value; the energize line has the real amount 1250.
