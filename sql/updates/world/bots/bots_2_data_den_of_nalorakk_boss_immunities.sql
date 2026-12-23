-- Den of Nalorakk: crowd-control immunity (upstream's creature_immunities -172, MechanicsMask 1234599670: charm,
-- disorient, distract, fear, grip, root, silence, sleep, snare, stun, freeze, knockout, polymorph, banish, shackle,
-- turn, horror, daze, sapped) for the three bosses, the five creatures Method's Den of Nalorakk guide
-- (method.gg/guides/dungeons/den-of-nalorakk) lists as immune to crowd control and Spirit of Hunger's Starvation
-- Effigy: The Hoardmonger 241812, Sentinel of Winter 244100, Nalorakk 246404, Spirit of Hunger 245855, Grizzled
-- Warbringer 245146, Loa Speaker Nanea 244889, Avatar of Determination 241869, The Winter Squall 250478 (the last two
-- have no spawns) and Starvation Effigy 245567.
-- Source: Warcraft Logs combat-log IMMUNE results (hitType 10) in 12 top Mythic+ Den of Nalorakk runs. Master of the
-- Glaive 213405 (a snare only) is IMMUNE on all three bosses (274 Hoardmonger, 198 Sentinel, 196 Nalorakk) and these
-- creatures while it lands on ordinary trash; Death Grip's pull 49576 and Gorefiend's Grasp 108199 (grip), Charge /
-- Immobilized / The Hunt (root), Storm Bolt / Absolute Zero / Rake / Capacitor Totem / Earthquake (stun), Tightening
-- Grasp (silence) and Blind / Blinding Sleet (disorient) are IMMUNE too; taunts land. Fractured Shivercore 244759
-- takes stuns, roots and Blind, so it keeps no immunity.
-- Without it a Protection Warrior's Shield Charge (385954, 4 s stun) holds a boss stunned when an ability's event
-- runs: the cast returns SPELL_FAILED_PREVENTED_BY_MECHANIC and the ability is lost (Sentinel of Winter's Glacial
-- Torment), and a stun during Frozen Tempest cancels the channel.

UPDATE `creature_template` SET `CreatureImmunitiesId`=-172, `ScriptName`='npc_den_of_nalorakk_loa_speaker_nanea' WHERE `entry`=244889;
