-- Quest 14154 "By the Skin of His Teeth" (Gilneas, Worgen starter): "Survive while holding back the
-- worgen for 2 minutes." The quest has no objectives and carries QUEST_FLAGS_COMPLETION_EVENT, so only
-- its event completes it. That event is spell 68218 "By the Skin of His Teeth" (SpellEffect 71326: aura
-- 23 PERIODIC_TRIGGER_SPELL, period 119000 ms, duration index 4 = 120 s, target caster) whose trigger
-- 66915 "Skin of His Teeth Complete" is SPELL_EFFECT_QUEST_COMPLETE (16) for 14154. Nothing applied
-- 68218, so the quest could never complete and 26129 -> 14159 -> the rest of the Gilneas City chain
-- was blocked behind it. Player::AddQuest casts quest_template_addon.SourceSpellID on accept.
UPDATE `quest_template_addon` SET `SourceSpellID` = 68218 WHERE `ID` = 14154;
