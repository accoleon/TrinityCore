-- In Memory of Ysera (66011), Ohn'ahran Plains: its three objectives are credited in order at the shrine of Ysera.
-- 423695 "Follow Celina and Felina" (188916): the walk ends at the shrine; a custom sphere areatrigger (radius 10,
-- on the shrine top, 40 yd above the plain) credits 188916 on entry while the objective is open.
-- 427042 "Speak to Theramus" (189019): Theramus 187270's option "I understand." (menu 229177) credits 189019.
-- 427055 "Shrine restored" (189020): the same pick credits 189020 right after (the objective is SEQUENCED behind
-- 427042). One event per invoker: a timed action list on Theramus holds one invoker at a time and refuses a
-- second player's call while it runs.
-- Every credit is gated on 66011 incomplete in the invoker's log and that objective still at 0.
-- The areatrigger id is outside the generated LoreWalker range (99451001-99459999) that file re-creates wholesale.

DELETE FROM `areatrigger` WHERE `SpawnId`=99460001;
INSERT INTO `areatrigger` (`SpawnId`, `AreaTriggerCreatePropertiesId`, `IsCustom`, `MapId`, `PosX`, `PosY`, `PosZ`, `Orientation`, `PhaseUseFlags`, `ScriptName`, `Comment`) VALUES
(99460001, 99460001, 1, 2444, -1904.5, 4932, 103, 0, 1, 'SmartAreaTriggerAI', 'Shrine of Ysera - Follow Celina and Felina (66011) credit 188916');

DELETE FROM `areatrigger_create_properties` WHERE `Id`=99460001;
INSERT INTO `areatrigger_create_properties` (`Id`, `IsCustom`, `AreaTriggerId`, `IsAreatriggerCustom`, `ShapeData0`, `ShapeData1`) VALUES
(99460001, 1, 99460001, 1, 10, 10);

DELETE FROM `areatrigger_template` WHERE `Id`=99460001;
INSERT INTO `areatrigger_template` (`Id`, `IsCustom`) VALUES
(99460001, 1);

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=22 AND (`SourceGroup`, `SourceEntry`) IN ((1, 99460001), (107, 187270), (108, 187270));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(22, 1, 99460001, 12, 0, 47, 0, 66011, 8, 0, '', 'Shrine of Ysera areatrigger credit only while In Memory of Ysera is incomplete'),
(22, 1, 99460001, 12, 0, 48, 0, 423695, 0, 0, '', 'Shrine of Ysera areatrigger credit only while objective 423695 is 0'),
(22, 107, 187270, 0, 0, 47, 0, 66011, 8, 0, '', 'Theramus gossip credit 189019 only while In Memory of Ysera is incomplete'),
(22, 107, 187270, 0, 0, 48, 0, 427042, 0, 0, '', 'Theramus gossip credit 189019 only while objective 427042 is 0'),
(22, 108, 187270, 0, 0, 47, 0, 66011, 8, 0, '', 'Theramus gossip credit 189020 only while In Memory of Ysera is incomplete'),
(22, 108, 187270, 0, 0, 48, 0, 427055, 0, 0, '', 'Theramus gossip credit 189020 only while objective 427055 is 0');

DELETE FROM `smart_scripts` WHERE `entryorguid`=99460001 AND `source_type`=12;
DELETE FROM `smart_scripts` WHERE `entryorguid`=187270 AND `source_type`=0 AND `link`=0 AND `id` IN (106, 107);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(187270, 0, 106, 0, 62, 229177, 33, 189019, 7, 'Theramus - On gossip option 0 menu 229177 selected - Kill credit 189019 (In Memory of Ysera: Speak to Theramus)'),
(187270, 0, 107, 0, 62, 229177, 33, 189020, 7, 'Theramus - On gossip option 0 menu 229177 selected - Kill credit 189020 (In Memory of Ysera: Shrine restored)'),
(99460001, 12, 0, 0, 46, 0, 33, 188916, 7, 'Shrine of Ysera - On unit enter - Kill credit 188916 (In Memory of Ysera: Follow Celina and Felina)');
