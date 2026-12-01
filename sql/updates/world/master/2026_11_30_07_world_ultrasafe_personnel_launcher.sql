-- Quest 25839 "The Ultrasafe Personnel Launcher" (Dun Morogh): the player clicks the Ultrasafe Personnel Launcher 41398,
-- is seated (77424 "Prepare for Launch!", CONTROL_VEHICLE on the launcher), and the launcher fires them along its facing
-- toward Frostmane Retreat: it ejects the passenger and casts 77431 "Force Cast Deploy-a-tron" on them, which makes the
-- passenger cast 77393 "Ultrasafe Personnel Launcher" (KNOCK_BACK along the facing, the Gnomish VLD Parachute feather
-- fall, QUEST_COMPLETE 25839). The passenger must be ejected first: Spell::EffectKnockBack skips a rooted (seated) target.
-- The eject and the cast run in the same update (the 0 ms rows of a timed action list fire in the pass that ran the
-- row before them): a gap lets a clicker that is still beside the launcher board it again, and the cast then finds it
-- seated (credit without the flight, the passenger left on the launcher).
-- The Launch "Platform" 41327 at the same spot carried the only spellclick row, 59099 "Destroy Platform Event" (Eye of
-- Eternity), which seats no one.

-- Launch "Platform" 41327: not clickable
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=41327 AND `spell_id`=59099;
UPDATE `creature_template` SET `npcflag`=`npcflag`&~16777216 WHERE `entry`=41327;

-- Ultrasafe Personnel Launcher 41398: the clicker casts 77424 on the launcher and is seated
UPDATE `creature_template` SET `npcflag`=`npcflag`|16777216, `AIName`='SmartAI' WHERE `entry`=41398;
DELETE FROM `npc_spellclick_spells` WHERE `npc_entry`=41398;
INSERT INTO `npc_spellclick_spells` (`npc_entry`,`spell_id`,`cast_flags`,`user_type`) VALUES
(41398,77424,1,0);

DELETE FROM `smart_scripts` WHERE (`entryorguid`=41398 AND `source_type`=0) OR (`entryorguid`=4139800 AND `source_type`=9);
INSERT INTO `smart_scripts` (`entryorguid`,`source_type`,`id`,`link`,`event_type`,`event_phase_mask`,`event_chance`,`event_flags`,`event_param1`,`event_param2`,`event_param3`,`event_param4`,`event_param5`,`action_type`,`action_param1`,`action_param2`,`action_param3`,`action_param4`,`action_param5`,`action_param6`,`target_type`,`target_param1`,`target_param2`,`target_param3`,`target_x`,`target_y`,`target_z`,`target_o`,`comment`) VALUES
(41398,0,0,0,27,0,100,0,0,0,0,0,0,80,4139800,2,0,0,0,0,1,0,0,0,0,0,0,0,'Ultrasafe Personnel Launcher - On Passenger Boarded - Run Script'),
(4139800,9,0,0,0,0,100,0,1500,1500,0,0,0,157,0,0,0,0,0,0,7,0,0,0,0,0,0,0,'Ultrasafe Personnel Launcher - Actionlist - Invoker Exit Vehicle'),
(4139800,9,1,0,0,0,100,0,0,0,0,0,0,11,77431,2,0,0,0,0,7,0,0,0,0,0,0,0,'Ultrasafe Personnel Launcher - Actionlist - Cast ''Force Cast Deploy-a-tron'' on Invoker'),
(4139800,9,2,0,0,0,100,0,0,0,0,0,0,28,77424,0,0,0,0,0,7,0,0,0,0,0,0,0,'Ultrasafe Personnel Launcher - Actionlist - Remove Aura ''Prepare for Launch!'' from Invoker');
