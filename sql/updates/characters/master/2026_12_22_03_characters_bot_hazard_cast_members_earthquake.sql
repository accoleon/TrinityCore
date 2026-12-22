-- bot_hazard_spell_area trigger_kind 'cast_members': a creature cast that, when it ends, lands area_spell_id at some of the players it
-- fights, where they stand then. In the cast's last 3 s every member but the caster's victim takes the area it may get away from the others
-- (BotHazard::GetCarriedArea), as the bearer of an 'aura' row does.
ALTER TABLE `bot_hazard_spell_area` MODIFY `trigger_kind` enum('aura','cast','cast_spots','cast_line','cast_members') NOT NULL;

-- Den of Nalorakk, Loa Speaker Nanea 244889: Earthquake 1296722 (4 s cast) lands 1247366 (10 yd, and a patch for 30 s) at two random players.
DELETE FROM `bot_hazard_spell_area` WHERE `trigger_spell_id` = 1296722;
INSERT INTO `bot_hazard_spell_area` (`trigger_spell_id`,`trigger_kind`,`area_spell_id`,`gather_entry`,`comment`) VALUES
(1296722,'cast_members',1247366,0,'Earthquake (Loa Speaker Nanea 244889): 1247366 at two random players where they stand at the end of the cast');
