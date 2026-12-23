-- Send It!: the Supply Portal's "I'm ready to deliver mail!" option starts the delivery (its kill credit and the
-- Delivering mail! aura, whose override bar holds Throw Mail); a Kirin Tor Apprentice hit by Throw Mail's missile
-- counts one package. Opening an apprentice's gossip credits nothing.
-- Supply Portal gossip option, shown while the quest's start-delivery objective is not credited
-- Supply Portal: the option credits the start of the delivery and puts Delivering mail! on the player
-- Kirin Tor Apprentice: a package lands on the Hit By Mail missile, not on opening its gossip
-- Throw Mail and its Hit By Mail missile land on Kirin Tor Apprentices only

DELETE FROM `conditions` WHERE (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`) IN ((13, 1, 373444), (13, 1, 384039), (15, 4107, 1));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(13, 1, 373444, 0, 0, 31, 0, 3, 189241, 0, '', 'Throw Mail - target Kirin Tor Apprentice'),
(13, 1, 384039, 0, 0, 31, 0, 3, 189241, 0, '', 'Hit By Mail [DNT] - target Kirin Tor Apprentice'),
(15, 4107, 1, 0, 0, 48, 0, 429195, 0, 0, '', 'Supply Portal - show "I\'m ready to deliver mail!" while Send It! objective Start delivering mail is 0');

DELETE FROM `gossip_menu_option` WHERE `MenuID`=4107 AND `OptionID`=1;
INSERT INTO `gossip_menu_option` (`MenuID`, `GossipOptionID`, `OptionID`, `OptionText`) VALUES
(4107, 55697, 1, 'I\'m ready to deliver mail!');

DELETE FROM `smart_scripts` WHERE `entryorguid`=189241 AND `source_type`=0;
DELETE FROM `smart_scripts` WHERE `entryorguid`=188915 AND `source_type`=0 AND (`id`, `link`) IN ((1, 2), (2, 3), (3, 0));
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `event_param2`, `action_type`, `action_param1`, `action_param2`, `target_type`, `comment`) VALUES
(188915, 0, 1, 2, 62, 4107, 1, 33, 190082, 0, 7, 'Supply Portal - On gossip option 1 selected - Quest credit \'Start delivering mail\''),
(188915, 0, 2, 3, 61, 0, 0, 85, 373488, 2, 7, 'Supply Portal - Linked - Invoker cast \'Delivering mail!\''),
(188915, 0, 3, 0, 61, 0, 0, 72, 0, 0, 7, 'Supply Portal - Linked - Close gossip'),
(189241, 0, 0, 0, 8, 384039, 0, 33, 189241, 0, 7, 'Kirin Tor Apprentice - On spell hit \'Hit By Mail [DNT]\' - Quest credit \'Packages Delivered\'');
