# Item 986 - Faith's Armor 406101
- Script spell_pal_faiths_armor (spell_paladin.cpp): Protection accepts only proc spell 53600, other specs only 85673; the paladin casts 379017 on itself.
- Final boot check (faiths_armor.check): 4 PASS. Warning "Spell 406101 [EffectIndex" count 0; 6 script lines on 53600, buff present each time; no DBErrors line.
- Armor: 1880 -> 1973 (x1.049). 379017 BasePoints 20; aura amount 5 on a Protection paladin: the Protection Paladin spec aura 137028 effect 14 is SPELL_AURA_ADD_FLAT_MODIFIER_BY_SPELL_LABEL (219), op PointsIndex0, -15, label 2603, a label 379017 carries (20 - 15 = 5). This is client data, applied by WorldObject::ApplyEffectModifiers; other specs keep 20.
- Only one paladin bot knows 406101 (Andra, Protection); no non-Protection run (85673 gives no line from her, as designed).
