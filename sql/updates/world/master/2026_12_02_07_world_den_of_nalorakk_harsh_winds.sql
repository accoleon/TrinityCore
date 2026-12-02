-- The Winter Squall 250478: the Harsh Winds warning, a raid boss emote (Type 41) sent map-wide by the instance script at
-- each cycle start. The retail text has no broadcast_text row, so the text is literal.
DELETE FROM `creature_text` WHERE `CreatureID`=250478;
INSERT INTO `creature_text` (`CreatureID`,`GroupID`,`ID`,`Text`,`Type`,`Language`,`Probability`,`Emote`,`Duration`,`Sound`,`BroadcastTextId`,`TextRange`,`comment`) VALUES
(250478,0,0,'|cFFFF0000|Hspell:1252825|h[Harsh Winds]|h|r begin to form.',41,0,100,0,0,0,0,3,'The Winter Squall - Harsh Winds warning (raid boss emote, instance_den_of_nalorakk)');
