-- Worn procs whose strike hits every enemy round the target the wearer strikes, in combat or not: the aura is its own condition. A member of a
-- dungeon run holds its attacks on a target while the strike would reach a creature nobody has pulled (`BotDungeonMgr::ProcOpenAllowed`).
DELETE FROM `bot_spell_strike_area` WHERE `spell_id` = `needs_aura` AND `spell_id` IN (1310082,1310208,1291718);
INSERT INTO `bot_spell_strike_area` (`spell_id`,`strike_spell_id`,`needs_aura`,`comment`) VALUES
(1310082,1310088,1310082,'Call the Swarm: Acidbrood Scourge (spell_item_midnight_aoe_damage_proc)'),
(1310208,1310209,1310208,'Void Eruption (spell_item_midnight_aoe_damage_proc)'),
(1291718,1306639,1291718,'Venomfang: Venomfang Burst (spell_item_venomfang_debuff)');
