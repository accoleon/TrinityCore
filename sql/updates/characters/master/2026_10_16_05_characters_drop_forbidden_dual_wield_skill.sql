-- Item 624: warriors and monks never have skill 118 (Dual Wield) per SkillRaceClassInfo; the spec passive
-- grant stored it anyway and _LoadSkills logged "forbidden skill" every login. Drop the stored rows
-- (a DK row with value 1 max 1 is the spec grant; a legit DK row scales with level).
DELETE FROM `character_skills` WHERE `skill` = 118 AND `guid` IN (SELECT `guid` FROM `characters` WHERE `class` IN (1, 10));
DELETE FROM `character_skills` WHERE `skill` = 118 AND `value` = 1 AND `max` = 1 AND `guid` IN (SELECT `guid` FROM `characters` WHERE `class` = 6);
