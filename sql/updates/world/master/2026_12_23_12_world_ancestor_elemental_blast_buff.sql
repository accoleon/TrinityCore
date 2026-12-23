-- Elemental Blast 465717 of a departing Ancestor (Final Calling 443446) leaves its Critical Strike, Haste or Mastery buff on the shaman, as the
-- shaman's own blast and its Overload do.
DELETE FROM `spell_script_names` WHERE `spell_id`=465717 AND `ScriptName`='spell_sha_elemental_blast';
INSERT INTO `spell_script_names` (`spell_id`,`ScriptName`) VALUES
(465717,'spell_sha_elemental_blast');
