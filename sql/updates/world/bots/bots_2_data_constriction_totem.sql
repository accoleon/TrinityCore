-- quest 25792 "Pushing Forward". Rune of Fire (56009) casts 77314 "Burn Constriction Totem" (DUMMY effect,
-- TARGET_UNIT_NEARBY_ENTRY, conditioned to Constriction Totem 41202); nothing reacted on the totem, so no objective 266596 credit.
-- the totem credits the quest objective on the hit and leaves (respawn 120 s), so the next use picks another totem

UPDATE `creature_template` SET `AIName`='SmartAI' WHERE `entry`=41202;

DELETE FROM `smart_scripts` WHERE `entryorguid`=41202 AND `source_type`=0;
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `action_param_string`, `target_type`, `target_param_string`, `comment`) VALUES
(41202, 0, 0, 0, 8, 77314, 33, 41202, '', 7, '', 'Constriction Totem - On Spell Hit Burn Constriction Totem - Quest Credit'),
(41202, 0, 1, 0, 8, 77314, 41, 2000, '', 1, '', 'Constriction Totem - On Spell Hit Burn Constriction Totem - Despawn');
