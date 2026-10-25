-- Pool mode of a roster bot (roadmap item 599): `auto` is the pool's bot, `staged` is a test's or
-- an agent's bot that the pool never caps, sweeps or counts.
ALTER TABLE `character_bot_roster` ADD COLUMN `mode` ENUM('auto','staged') NOT NULL DEFAULT 'auto';
