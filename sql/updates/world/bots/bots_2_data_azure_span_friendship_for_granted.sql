-- R.A.D.D.E.R.E.R (373061): its aura targets the nearby Main Dragon Console; the script credits the console, plays the barrier dialogue and credits Lathos Sunband
-- Lathos Sunband: the barrier credit comes from the R.A.D.D.E.R.E.R dialogue, not from opening his gossip

DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceGroup`=1 AND `SourceEntry`=373061;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`, `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`, `ConditionStringValue1`, `Comment`) VALUES
(13, 1, 373061, 0, 0, 31, 0, 3, 189911, 0, '', 'R.A.D.D.E.R.E.R - target Main Dragon Console');

UPDATE `creature_template` SET `faction`=35, `npcflag`=3 WHERE `entry`=189792;

DELETE FROM `spell_script_names` WHERE `spell_id`=373061;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(373061, 'spell_azure_span_radderer');
