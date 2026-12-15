-- The Venomous Abyss bosses: the raid boss mechanic immunities (creature_immunities -173: charm, disorient, disarm, distract,
-- fear, grip, root, silence, sleep, snare, stun, freeze, knockout, polymorph, banish, shackle, turn, horror, daze, sap). A
-- Death Grip (mechanic grip) no longer pulls a boss that holds its ground, such as the Twin Fangs in the venom.
UPDATE `creature_template` SET `CreatureImmunitiesId` = -173 WHERE `CreatureImmunitiesId` = 0 AND `entry` IN
(257347, -- Sszorak
 257361, -- Vexhul
 257368, -- Ithraz
 257911, -- Zul'jan
 258557, -- Breath of Ula'tek
 258558, -- Blood of Ula'tek
 259181, -- Vashnik the Malignant
 259555, -- Gore-Rattle
 259854, -- Hex Lord Malacrass
 261835, -- First Mate Nama
 261843, -- Scrollsage Iku
 261848, -- Trader Gebbo
 268956); -- Ula'tek
