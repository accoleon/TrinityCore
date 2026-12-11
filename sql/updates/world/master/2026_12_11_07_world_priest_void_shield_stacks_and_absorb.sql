-- 1253591 Master the Darkness (the Void Shield upgrade, CumulativeAura 2): a Power Word: Shield cast spends one stack,
-- not the whole aura, so a second upgrade gained before the shield is cast is kept (PROC_ATTR_USE_STACKS_FOR_CHARGES).
UPDATE `spell_proc` SET `AttributesMask` = `AttributesMask` | 0x10 WHERE `SpellId` = 1253591;
-- 1253593 Void Shield: the Power Word: Shield absorb script (the absorb crits at the caster's crit chance; Shield
-- Discipline refunds mana when an enemy breaks the shield).
DELETE FROM `spell_script_names` WHERE `spell_id` = 1253593 AND `ScriptName` = 'spell_pri_power_word_shield';
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES
(1253593, 'spell_pri_power_word_shield');
