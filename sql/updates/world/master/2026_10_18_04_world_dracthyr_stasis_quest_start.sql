-- 366636 Stasis offers quest 64864 (not auto-accept): Spell::EffectQuestStart accepts it for a bot
-- session, so the bot-only spell script binding is removed
DELETE FROM `spell_script_names` WHERE `spell_id`=366636 AND `ScriptName`='spell_dracthyr_stasis_quest_start';
