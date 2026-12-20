-- Nalorakk (246404) Mythic and Mythic Keystone abilities: Overwhelming Onslaught (1243569, 1297792) with Zul'jarra's
-- Defensive Stance (1261776) and Stunned (1297796), and Forceful Slam (1297797).
DELETE FROM `spell_script_names` WHERE `ScriptName` IN ('spell_nalorakk_onslaught_start','spell_nalorakk_overwhelming_onslaught','spell_nalorakk_defensive_stance','spell_nalorakk_onslaught_stun','spell_nalorakk_forceful_slam');
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(1243569,'spell_nalorakk_onslaught_start'),
(1297792,'spell_nalorakk_overwhelming_onslaught'),
(1261776,'spell_nalorakk_defensive_stance'),
(1297796,'spell_nalorakk_onslaught_stun'),
(1297797,'spell_nalorakk_forceful_slam');

-- 1243569 effect 0 (TARGET_UNIT_SRC_AREA_ENTRY) and 1297796 effects 0 and 1 (TARGET_UNIT_NEARBY_ENTRY): the arena Zul'jarra.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry` IN (1243569,1297796);
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`ConditionStringValue1`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,1,1243569,0,0,51,0,5,246409,11000494,'',0,0,0,'','Overwhelming Onslaught - effect 0 targets the arena Zul''jarra (spawn 11000494)'),
(13,3,1297796,0,0,51,0,5,246409,11000494,'',0,0,0,'','Overwhelming Onslaught stun - effects 0 and 1 target the arena Zul''jarra (spawn 11000494)');
