-- R.A.D.D.E.R.E.R (373061): its aura targets the nearby Main Dragon Console; the script credits the console, plays the barrier dialogue and credits Lathos Sunband
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId`=13 AND `SourceEntry`=373061;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`,`SourceGroup`,`SourceEntry`,`SourceId`,`ElseGroup`,`ConditionTypeOrReference`,`ConditionTarget`,`ConditionValue1`,`ConditionValue2`,`ConditionValue3`,`NegativeCondition`,`ErrorType`,`ErrorTextId`,`ScriptName`,`Comment`) VALUES
(13,1,373061,0,0,31,0,3,189911,0,0,0,0,'','R.A.D.D.E.R.E.R - target Main Dragon Console');

DELETE FROM `spell_script_names` WHERE `spell_id`=373061 AND `ScriptName`='spell_azure_span_radderer';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(373061,'spell_azure_span_radderer');

-- Lathos Sunband: the barrier credit comes from the R.A.D.D.E.R.E.R dialogue, not from opening his gossip
DELETE FROM `smart_scripts` WHERE `entryorguid`=189792 AND `source_type`=0 AND `id`=100;
UPDATE `creature_template` SET `AIName`='' WHERE `entry`=189792 AND `AIName`='SmartAI' AND `ScriptName`='';
