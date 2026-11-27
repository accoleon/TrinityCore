-- Den of Nalorakk: crowd-control immunity for the three bosses and the five creatures Method's Den of Nalorakk guide
-- (method.gg/guides/dungeons/den-of-nalorakk) lists as immune to crowd control: The Hoardmonger 241812, Sentinel of
-- Winter 244100, Nalorakk 246404, Spirit of Hunger 245855, Grizzled Warbringer 245146, Loa Speaker Nanea 244889,
-- Avatar of Determination 241869 and The Winter Squall 250478 (the last two have no spawns).
-- Mask source: Warcraft Logs, 12 top Mythic+ Den of Nalorakk runs (encounter 12825). On retail these take no stun,
-- root, silence, disorient, incapacitate or polymorph, but snares land (Consecration 204242, spell mechanic 11 snare,
-- applies to all three bosses in 9 of 12 runs). Fractured Shivercore 244759 takes stuns, roots and Blind, so it keeps
-- no immunity. The row is upstream's dungeon-boss set -164 (1234599606) without snare (bit 11): charm, disorient,
-- distract, fear, root, silence, sleep, stun, freeze, knockout, polymorph, banish, shackle, turn, horror, daze,
-- sapped. Its id is far below upstream's server-side ids (-1 .. -205).
-- Without it a Protection Warrior's Shield Charge (385954, 4 s stun) holds a boss stunned when an ability's event
-- runs: the cast returns SPELL_FAILED_PREVENTED_BY_MECHANIC and the ability is lost (Sentinel of Winter's Glacial
-- Torment), and a stun during Frozen Tempest cancels the channel.
DELETE FROM `creature_immunities` WHERE `ID`=-100001;
INSERT INTO `creature_immunities` (`ID`,`SchoolMask`,`DispelTypeMask`,`MechanicsMask`,`Effects`,`Auras`,`ImmuneAoE`,`ImmuneChain`,`Comment`) VALUES
(-100001,0,0,1234597558,'','',0,0,'Den of Nalorakk bosses and crowd-control-immune creatures: -164 without snare');
UPDATE `creature_template` SET `CreatureImmunitiesId`=-100001 WHERE `entry` IN (241812,244100,246404,245855,245146,244889,241869,250478);
