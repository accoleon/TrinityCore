-- Sentinel of Winter (244100): the boss immunities upstream gives its dungeon bosses (creature_immunities -164:
-- charm, disorient, distract, fear, root, silence, sleep, snare, stun, freeze, knockout, polymorph, banish, shackle,
-- turn, horror, daze, sapped). Without them a Protection Warrior's Shield Charge (385954, 4 s stun) holds the boss
-- stunned when an ability's event runs, the cast returns SPELL_FAILED_PREVENTED_BY_MECHANIC and Glacial Torment,
-- Raging Squall or Shattering Frostspike is lost, and a stun during Frozen Tempest cancels the channel.
UPDATE `creature_template` SET `CreatureImmunitiesId`=-164 WHERE `entry`=244100;
