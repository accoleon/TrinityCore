-- Wulferd's Award-Winning Camera (66524), The Waking Shores: photograph a Proto-Dragon Egg, an Optimistic Whelp and a
-- Hungry Proto-Drake.
-- The camera 192465 casts 372822, which triggers 372817: an OVERRIDE_SPELLS aura with OverrideSpellData 2144, whose one
-- spell is Catalog 372815 (DUMMY, TARGET_UNIT_CONE_CASTER_TO_DEST_ENTRY, 30 degrees, 70 yd). The objectives are the
-- credit creatures 189775 "Camera Credit Egg [DNT]", 193743 "Camera Credit Whelp [DNT]" and 193745 "Camera Credit
-- Juvenile [DNT]"; nothing in this tree, the LoreWalker TDB or the DB2 spell effects credits them, and Catalog has no
-- target conditions. All rows below are inferred from the spell data and the quest text:
-- conditions -> Catalog's cone accepts only Proto-Dragon Egg 193793, Optimistic Whelp 191284 and Hungry
-- Proto-Drake 192716;
-- smart_scripts -> each of those, hit by Catalog, gives its credit creature's kill credit to the caster;
-- creature -> one Hungry Proto-Drake 192716 (the friendly, unspawned template) over the water at the guide's
-- "Photograph a Hungry Proto-Drake Catching a Fish" point; the drake 191703 nearby is hostile and
-- 170 yd away.
-- The timing of the retail photographs (the whelp after it jumps to take off, the drake after it grabs the fish) is
-- not modelled: the creature in the cone is enough.

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry`=372815 AND `SourceId`=0 AND `ConditionTypeOrReference`=31 AND `ConditionTarget`=0 AND `ConditionValue1`=3 AND `ConditionValue3`=0 AND `ConditionStringValue1`='' AND (`ElseGroup`, `ConditionValue2`) IN ((0, 193793), (1, 191284), (2, 192716));
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(13, 1, 372815, 0, 0, 31, 0, 3, 193793, 0, '', 'Catalog - target Proto-Dragon Egg'),
(13, 1, 372815, 0, 1, 31, 0, 3, 191284, 0, '', 'Catalog - target Optimistic Whelp'),
(13, 1, 372815, 0, 2, 31, 0, 3, 192716, 0, '', 'Catalog - target Hungry Proto-Drake');

DELETE FROM `creature` WHERE `guid`=99466522;
INSERT INTO `creature` (`guid`, `id`, `map`, `zoneId`, `areaId`, `position_x`, `position_y`, `position_z`, `orientation`) VALUES
(99466522, 192716, 2444, 13644, 13733, 1186.48, 1153.28, 27.5, 2);

UPDATE `creature_template` SET `faction`=35, `AIName`='SmartAI' WHERE `entry` IN (191284, 192716, 193793);

DELETE FROM `smart_scripts` WHERE `source_type`=0 AND `entryorguid` IN (191284, 192716, 193793);
INSERT INTO `smart_scripts` (`entryorguid`, `source_type`, `id`, `link`, `event_type`, `event_param1`, `action_type`, `action_param1`, `target_type`, `comment`) VALUES
(191284, 0, 0, 0, 8, 372815, 33, 193743, 7, 'Optimistic Whelp - On Spellhit Catalog - Quest Credit Camera Credit Whelp [DNT] to Invoker'),
(192716, 0, 0, 0, 8, 372815, 33, 193745, 7, 'Hungry Proto-Drake - On Spellhit Catalog - Quest Credit Camera Credit Juvenile [DNT] to Invoker'),
(193793, 0, 0, 0, 8, 372815, 33, 189775, 7, 'Proto-Dragon Egg - On Spellhit Catalog - Quest Credit Camera Credit Egg [DNT] to Invoker');
