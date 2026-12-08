-- Free Air: the Elemental Disguise extra action button (378887, OVERRIDE_SPELLS -> OverrideSpellData 2183 = 378814)
-- is given in Vakthros Summit and Vakthros while the quest is incomplete.
DELETE FROM `spell_area` WHERE `spell`=378887 AND `area` IN (14017,14089);
INSERT INTO `spell_area` (`spell`,`area`,`quest_start`,`quest_end`,`aura_spell`,`racemask`,`gender`,`flags`,`quest_start_status`,`quest_end_status`) VALUES
(378887,14017,66007,0,0,0,2,3,8,11),
(378887,14089,66007,0,0,0,2,3,8,11);
