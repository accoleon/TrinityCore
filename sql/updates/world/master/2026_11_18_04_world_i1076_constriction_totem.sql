-- Item 1076: quest 25792 "Pushing Forward". Rune of Fire (56009) casts 77314 "Burn Constriction Totem" (DUMMY effect,
-- TARGET_UNIT_NEARBY_ENTRY, conditioned to Constriction Totem 41202); nothing reacted on the totem, so no objective 266596 credit.

-- the totem credits the quest objective on the hit and leaves (respawn 120 s), so the next use picks another totem
UPDATE `creature_template` SET `AIName` = 'SmartAI' WHERE `entry` = 41202;
DELETE FROM `smart_scripts` WHERE `entryorguid` = 41202 AND `source_type` = 0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `Difficulties`, `event_type`, `event_phase_mask`, `event_chance`, `event_flags`, `event_param1`, `event_param2`, `event_param3`, `event_param4`, `event_param5`, `event_param_string`, `action_type`, `action_param1`, `action_param2`, `action_param3`, `action_param4`, `action_param5`, `action_param6`, `action_param7`, `action_param_string`, `target_type`, `target_param1`, `target_param2`, `target_param3`, `target_param4`, `target_param_string`, `target_x`, `target_y`, `target_z`, `target_o`, `comment`) VALUES
(41202, 0, 0, 0, '', 8, 0, 100, 0, 77314, 0, 0, 0, 0, '', 33, 41202, 0, 0, 0, 0, 0, 0, '', 7, 0, 0, 0, 0, '', 0, 0, 0, 0, 'Constriction Totem - On Spell Hit Burn Constriction Totem - Quest Credit'),
(41202, 0, 1, 0, '', 8, 0, 100, 0, 77314, 0, 0, 0, 0, '', 41, 2000, 0, 0, 0, 0, 0, 0, '', 1, 0, 0, 0, 0, '', 0, 0, 0, 0, 'Constriction Totem - On Spell Hit Burn Constriction Totem - Despawn');
