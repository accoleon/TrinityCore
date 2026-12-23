-- Free Air: the Elemental Disguise extra action button (378887, OVERRIDE_SPELLS -> OverrideSpellData 2183 = 378814)
-- is given in Vakthros Summit and Vakthros while the quest is incomplete.

DELETE FROM `spell_area` WHERE `spell`=378887;
INSERT INTO `spell_area` (`spell`, `area`, `quest_start`, `aura_spell`, `racemask`, `gender`, `quest_start_status`) VALUES
(378887, 14017, 66007, 0, 0, 2, 8),
(378887, 14089, 66007, 0, 0, 2, 8);
