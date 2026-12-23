-- Restoring the Faith (quest 66057), The Waking Shores: in the client data the ride with Wrathion 191669 ends in
-- 376397 Obsidian Throne (scene 2955, credit 191657 "Travel with Wrathion to the Throne") and 376400 [DNT] RTC Complete
-- (teleport to its database destination, credit 191717 "Approach Wrathion and Sabellian"). The world data has no ride:
-- Wrathion 191669 has no spawn, no spellclick and no vehicle, and Wrathion 187045's gossip already gives 194621 and
-- 191657. That gossip now also has the player cast 376400 while the quest is incomplete, which sets the player down on
-- the throne's upper platform before Wrathion 187495 (the quest ender) and Sabellian 185894, with 191717 credited as
-- the ride's end gives it. The core holds 191717 until 191657 is complete (both are sequenced).
-- Destination: the upper platform floor (WMO group 67495) at z 390.52, on the navmesh, between the ender and Sabellian.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND `SourceGroup`=4 AND `SourceEntry`=187045;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(22, 4, 187045, 0, 0, 9, 0, 66057, 0, 0, '', 'Wrathion - [DNT] RTC Complete only while Restoring the Faith is incomplete');

DELETE FROM `smart_scripts` WHERE `entryorguid`=187045 AND `source_type`=0 AND (`id`, `link`) IN ((2, 3), (3, 0));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(187045, 0, 2, 3, 61, 33, 191657, 0, 7, 'On player opened gossip - Gossip player: Give kill credit - Kill Credit (191657)'),
(187045, 0, 3, 0, 61, 85, 376400, 2, 7, 'Wrathion - On player opened gossip - Invoker casts [DNT] RTC Complete (Restoring the Faith incomplete)');

DELETE FROM `spell_target_position` WHERE `ID`=376400;
INSERT INTO `spell_target_position` (`ID`, `EffectIndex`, `OrderIndex`, `MapID`, `PositionX`, `PositionY`, `PositionZ`, `Orientation`) VALUES
(376400, 1, 0, 2444, 2412, 2708, 390.52, 1.2);
