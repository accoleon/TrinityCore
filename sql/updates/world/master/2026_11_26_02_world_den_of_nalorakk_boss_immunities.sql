-- Den of Nalorakk: the boss immunity set upstream gives most of its dungeon bosses (creature_immunities -164: charm,
-- disorient, distract, fear, root, silence, sleep, snare, stun, freeze, knockout, polymorph, banish, shackle, turn,
-- horror, daze, sapped) for the three bosses and the five creatures Method's Den of Nalorakk guide
-- (method.gg/guides/dungeons/den-of-nalorakk) lists as immune to crowd control: The Hoardmonger 241812, Sentinel of
-- Winter 244100, Nalorakk 246404, Spirit of Hunger 245855, Grizzled Warbringer 245146, Loa Speaker Nanea 244889,
-- Avatar of Determination 241869 and The Winter Squall 250478 (the last two have no spawns). Without them a
-- Protection Warrior's Shield Charge (385954, 4 s stun) holds a boss stunned when an ability's event runs: the cast
-- returns SPELL_FAILED_PREVENTED_BY_MECHANIC and the ability is lost (Sentinel of Winter's Glacial Torment), and a
-- stun during Frozen Tempest cancels the channel.
UPDATE `creature_template` SET `CreatureImmunitiesId`=-164 WHERE `entry` IN (241812,244100,246404,245855,245146,244889,241869,250478);
