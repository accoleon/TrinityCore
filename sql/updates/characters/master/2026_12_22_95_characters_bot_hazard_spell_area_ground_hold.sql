-- bot_hazard_spell_area trigger_kind 'ground_hold': trigger_spell_id creates an areatrigger that hurts nobody, and area_spell_id is
-- the aura whoever stands in it has, which keeps pushes off. Its aura is put on by the areatrigger's script, where no scan can read
-- it: without a row the area is a hazard to leave. With one it is none, and in a circle for the whole party (bot_encounter soak
-- rules) it is where the members stand (BotHazard::HoldingGround).
ALTER TABLE `bot_hazard_spell_area` MODIFY `trigger_kind` enum('aura','cast','cast_spots','cast_line','cast_members','ground_hold') NOT NULL;

-- Den of Nalorakk: Snowdrift slows by 40% and makes immune to movement forces; neither spell has a damage effect.
DELETE FROM `bot_hazard_spell_area` WHERE `trigger_spell_id` IN (1234314,1266178);
INSERT INTO `bot_hazard_spell_area` (`trigger_spell_id`,`trigger_kind`,`area_spell_id`,`gather_entry`,`comment`) VALUES
(1234314,'ground_hold',1235841,0,'Snowdrift (Fractured Shivercore 244759, The Sentinel of Winter): holds against the storm of Frozen Tempest 1235656'),
(1266178,'ground_hold',1266193,0,'Snowdrift (Glacial Revenant 241876): the same ground, 20 s');
