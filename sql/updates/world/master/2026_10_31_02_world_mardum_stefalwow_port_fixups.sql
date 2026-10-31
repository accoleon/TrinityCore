-- Item 888: corrections to 2026_10_31_01_world_mardum_stefalwow_port, from the slice's first boot with it (DBErrors).

-- The 10 tracked Fel Spreaders (39279): their spawn_tracking_template rows (sniffed) carry PhaseUseFlags 1, so the
-- spawns take the same phase info or the core drops them from the spawn tracking.
UPDATE `creature` SET `phaseUseFlags` = 1 WHERE `guid` BETWEEN 70708400 AND 70708409 AND `id` = 97142;

-- Conversation 735 actor 0: stefalwow's sniff comment names Jace Darkweaver (93759); the row had neither a guid nor a creature id.
UPDATE `conversation_actors` SET `CreatureId` = 93759 WHERE `ConversationId` = 735 AND `Idx` = 0 AND `ConversationActorId` = 50100;

-- Devastator missiles / Caged Soul accessories have no spellclick data on this tip; not ported.
DELETE FROM `vehicle_template_accessory` WHERE `entry` IN (93762, 96279, 96732);
DELETE FROM `creature_template_addon` WHERE `entry` = 93280;

-- Loot of the 40077 demons (item 877's scope): their LootID was not ported, so the rows are unreferenced.
DELETE FROM `creature_loot_template` WHERE `Entry` IN (98482, 98483, 98484, 98486, 98497);

-- Generic bunnies used outside Mardum: keep their pre-port flags and auras.
UPDATE `creature_template_difficulty` SET `StaticFlags1` = 0, `VerifiedBuild` = 44730 WHERE `Entry` IN (33765, 37490) AND `DifficultyID` = 0;
UPDATE `creature_template_addon` SET `auras` = '' WHERE `entry` = 37490;

-- unit_flags3 values this core rejects ("disallowed unit_flags3"): keep the pre-port values.
UPDATE `creature_template` SET `unit_flags3`=0 WHERE `entry`=65183; -- Spirit Healer
UPDATE `creature_template` SET `unit_flags3`=0 WHERE `entry`=93280; -- Caged Soul
UPDATE `creature_template` SET `unit_flags3`=0 WHERE `entry`=93762; -- Legion Devastator
UPDATE `creature_template` SET `unit_flags3`=0 WHERE `entry`=95049; -- Demon Ward
UPDATE `creature_template` SET `unit_flags3`=0 WHERE `entry`=96159; -- Colossal Infernal
UPDATE `creature_template` SET `unit_flags3`=0 WHERE `entry`=96499; -- Jace Darkweaver
UPDATE `creature_template` SET `unit_flags3`=0 WHERE `entry`=96731; -- Legion Devastator
UPDATE `creature_template` SET `unit_flags3`=0 WHERE `entry`=96732; -- Legion Devastator
UPDATE `creature_template` SET `unit_flags3`=0 WHERE `entry`=96877; -- Ashtongue Stalker
UPDATE `creature_template` SET `unit_flags3`=0 WHERE `entry`=96884; -- Coilskar Sea-Caller
UPDATE `creature_template` SET `unit_flags3`=0 WHERE `entry`=96888; -- Shivarra Destroyer
UPDATE `creature_template` SET `unit_flags3`=16777216 WHERE `entry`=97142; -- Fel Spreader
UPDATE `creature_template` SET `unit_flags3`=0 WHERE `entry`=97382; -- Soul Harvester
UPDATE `creature_template` SET `unit_flags3`=0 WHERE `entry`=97624; -- Spire of Woe
UPDATE `creature_template` SET `unit_flags3`=0 WHERE `entry`=99003; -- Fel Cannon
UPDATE `creature_template` SET `unit_flags3`=0 WHERE `entry`=99759; -- Fiendish Creeper
UPDATE `creature_template` SET `unit_flags3`=0 WHERE `entry`=99914; -- Ashtongue Mystic
UPDATE `creature_template` SET `unit_flags3`=17301504 WHERE `entry`=100062; -- Fel Axe
UPDATE `creature_template` SET `unit_flags3`=0 WHERE `entry`=100161; -- Legion Devastator
UPDATE `creature_template` SET `unit_flags3`=0 WHERE `entry`=100510; -- The Fel Hammer
UPDATE `creature_template` SET `unit_flags3`=0 WHERE `entry`=100745; -- Fel Cannon
UPDATE `creature_template` SET `unit_flags3`=0 WHERE `entry`=100992; -- Fel Visage
UPDATE `creature_template` SET `unit_flags3`=0 WHERE `entry`=101603; -- Lesser Imp
UPDATE `creature_template` SET `unit_flags3`=0 WHERE `entry`=101696; -- Shadow Portal
UPDATE `creature_template` SET `unit_flags3`=0 WHERE `entry`=101748; -- Fel Geyser
UPDATE `creature_template` SET `unit_flags3`=0 WHERE `entry`=105316; -- Questioner Arev'naal
