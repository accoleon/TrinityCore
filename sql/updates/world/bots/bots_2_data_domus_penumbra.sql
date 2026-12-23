-- Domus Penumbra (86510) at Howling Ridge, Voidstorm: the talk option of Void Researcher Anomander, the bones and the
-- meat to click, Riftwalker Malloril and Innkeeper Hospitus, so that the four objectives a player has to do are credited.
-- The positions of the four new spawns are the points the quest guides name, on the server's floor there; the
-- orientations are estimated.
-- Anomander talks, Malloril is the flight master, Hospitus the innkeeper; the bones take a click.
-- The bones: the click throws one, and the throw's own effect credits the portal objective.
-- Each is offered while the quest is taken and its own objective is not complete.

DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`) IN ((15, 42172, 0), (18, 242259, 1229729), (32, 8, 516728));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(15, 42172, 0, 0, 0, 47, 0, 86510, 8, 0, '', 'Anomander gossip: Domus Penumbra taken'),
(15, 42172, 0, 0, 0, 48, 0, 469420, 0, 0, '', 'Anomander gossip: not yet talked to'),
(18, 242259, 1229729, 0, 0, 47, 0, 86510, 8, 0, '', 'Well-Gnawed Bones: Domus Penumbra taken'),
(18, 242259, 1229729, 0, 0, 48, 0, 457837, 0, 0, '', 'Well-Gnawed Bones: portal not yet established'),
(32, 8, 516728, 0, 0, 47, 0, 86510, 8, 0, '', 'Fresh Meat - Domus Penumbra taken'),
(32, 8, 516728, 0, 0, 48, 0, 457838, 0, 0, '', 'Fresh Meat - flight master not yet aided');

DELETE FROM `creature` WHERE `guid` IN (99893100, 99893101, 99893102);
INSERT INTO `creature` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `orientation`) VALUES
(99893100, 242259, 2771, 907.34, -447.09, -123.95, 0),
(99893101, 235703, 2771, 959.56, -398.26, -133.53, 4.7),
(99893102, 235701, 2771, 1033.47, -603.76, -112.58, 2.2);

UPDATE `creature_template` SET `faction`=35, `npcflag`=65537, `AIName`='SmartAI' WHERE `entry`=235701;
UPDATE `creature_template` SET `faction`=35, `npcflag`=8193 WHERE `entry`=235703;
UPDATE `creature_template` SET `faction`=35, `npcflag`=16777216 WHERE `entry`=242259;
UPDATE `creature_template` SET `KillCredit1`=259107, `faction`=35, `npcflag`=3, `AIName`='SmartAI' WHERE `entry`=248328;

DELETE FROM `creature_template_gossip` WHERE `CreatureID` IN (235701, 235703, 248328);
INSERT INTO `creature_template_gossip` (`CreatureID`, `MenuID`, `VerifiedBuild`) VALUES
(235701, 38644, 66527),
(235703, 38573, 66527),
(248328, 42172, 66527);

DELETE FROM `gameobject` WHERE `guid`=99872100;
INSERT INTO `gameobject` (`guid`, `id`, `map`, `position_x`, `position_y`, `position_z`, `rotation3`, `spawntimesecs`, `animprogress`, `state`) VALUES
(99872100, 516728, 2771, 957.52, -407.42, -133.64, 1, 10, 255, 1);

DELETE FROM `gossip_menu` WHERE `MenuID` IN (38573, 38644, 42172);
INSERT INTO `gossip_menu` (`MenuID`, `TextID`) VALUES
(38573, 16777215),
(38644, 16777215),
(42172, 16777215);

DELETE FROM `gossip_menu_option` WHERE `MenuID` IN (38573, 38644, 42172);
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionNpc`, `OptionText`, `OptionBroadcastTextID`, `Flags`, `VerifiedBuild`) VALUES
(38573, 134649, 0, 2, 'Show me where I can fly.', 12271, 0, 66527),
(38644, 132869, 0, 5, 'Bind your hearthstone to this inn.', 2822, 0, 66527),
(42172, 138232, 0, 0, '<Inquire about Anomander\'s research.>', 0, 1, 66527);

DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=242259;
INSERT INTO `npc_spellclick_spells` (`npc_entry`, `spell_id`, `cast_flags`) VALUES
(242259, 1229729, 1);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (235701, 248328);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(235701, 0, 0, 0, 64, 0, 153, 0, 7, 'Innkeeper Hospitus - On gossip opened - credit the talk'),
(248328, 0, 0, 1, 62, 42172, 33, 259107, 7, 'Void Researcher Anomander - On research option selected - credit the talk'),
(248328, 0, 1, 0, 61, 0, 72, 0, 7, 'Void Researcher Anomander - Linked - close gossip');
