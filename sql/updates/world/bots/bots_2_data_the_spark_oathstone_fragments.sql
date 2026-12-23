-- The Spark (quest 66354, Forgemaster Bazentus 186493) at the Earth-Warder's Forge, The Waking Shores: the world
-- data spawns neither its Oathstone Fragments (gameobject 378433) nor its Reformed Oathstone Fragments (gameobject
-- 377026), and nothing gives the "Fragments repaired" credit (objective 427574, creature 190234).
-- Both goobers are player-cast, per-player multi-interact (Data23, Data20): 378433 casts 376307 Kill Credit
-- (creature 191630, objective 427573) and 377026 casts 376309 Kill Credit (creature 191632, objective 427594).
-- The repair credit belongs to 373654 Kill Credit (creature 190234); no spell, conversation or script in the client
-- data or the reference data triggers it, so the fragments' use gives the invoker that credit after the dialogue's delay.
-- The core holds each credit until the previous sequenced objective is complete, so the order stays
-- placed -> repaired -> collected.
-- Point: the guide's map point (UiMap 2022 24.56, 60.90 -> world through UiMapAssignment 66185), z the forge's
-- WMO floor the surface probe reads there (208.39, the walkable layer above the forge base).

DELETE FROM `gameobject` WHERE `guid` IN (99470120, 99470121);
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99470120, 378433, 2444, 2132.53, 2696.05, 208.39, 1, 300, 255, 1),
(99470121, 377026, 2444, 2133.53, 2697.05, 208.39, 1, 300, 255, 1);

UPDATE `gameobject_template` SET `AIName`='SmartGameObjectAI' WHERE `entry`=378433;

DELETE FROM `smart_scripts` WHERE (`entryorguid`, `source_type`) IN ((378433, 1), (37843300, 9));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(378433, 1, 0, 0, 64, 1, 0, 80, 37843300, 2, 1, 'Oathstone Fragments - On Use - Run Script'),
(37843300, 9, 0, 0, 0, 5000, 5000, 33, 190234, 0, 7, 'Oathstone Fragments - After 5 seconds - Quest Credit \'Fragments repaired\'');
