-- Balance talents: Touch the Cosmos 450356 (Wrath / Starfire), Star Cascade 1271206 (Starfire launches a Starsurge),
-- Hail of Stars 469004 and Harmony of the Heavens 450558 (Starsurge / Starfall).

DELETE FROM `spell_script_names` WHERE (`spell_id`, `ScriptName`) IN ((78674, 'spell_dru_hail_of_stars'), (78674, 'spell_dru_harmony_of_the_heavens'), (78674, 'spell_dru_star_cascade_starsurge'), (78674, 'spell_dru_touch_the_cosmos_spend'), (190984, 'spell_dru_touch_the_cosmos'), (191034, 'spell_dru_hail_of_stars'), (191034, 'spell_dru_harmony_of_the_heavens'), (191034, 'spell_dru_touch_the_cosmos_spend'), (194153, 'spell_dru_star_cascade'), (194153, 'spell_dru_touch_the_cosmos'));
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(78674, 'spell_dru_hail_of_stars'),
(78674, 'spell_dru_harmony_of_the_heavens'),
(78674, 'spell_dru_star_cascade_starsurge'),
(78674, 'spell_dru_touch_the_cosmos_spend'),
(190984, 'spell_dru_touch_the_cosmos'),
(191034, 'spell_dru_hail_of_stars'),
(191034, 'spell_dru_harmony_of_the_heavens'),
(191034, 'spell_dru_touch_the_cosmos_spend'),
(194153, 'spell_dru_star_cascade'),
(194153, 'spell_dru_touch_the_cosmos');
