-- Quest 91281 "Midnight": retail pops it when a level 80+ character enters Stormwind City or Orgrimmar
-- (Quest Push 1271597, SPELL_EFFECT_QUEST_START, auto-accept via SpecialFlags 4) and the Image of Lady Liadrin (241677) also offers it.
-- flags 5 = AUTOCAST | IGNORE_AUTOCAST_ON_QUEST_STATUS_CHANGE: Player::SendQuestUpdate casts an AUTOCAST row on every status change of quest_end anywhere in the world, so an abandoned 91281 would be re-pushed outside the cities.
DELETE FROM `spell_area` WHERE `spell` = 1271597 AND `area` IN (1519, 1637);
INSERT INTO `spell_area` (`spell`, `area`, `quest_start`, `quest_start_status`, `quest_end`, `quest_end_status`, `aura_spell`, `racemask`, `gender`, `flags`) VALUES
(1271597, 1519, 0, 0, 91281, 1, 0, 0, 2, 5),
(1271597, 1637, 0, 0, 91281, 1, 0, 0, 2, 5);

DELETE FROM `creature_queststarter` WHERE `id` = 241677 AND `quest` = 91281;
INSERT INTO `creature_queststarter` (`id`, `quest`) VALUES (241677, 91281);
