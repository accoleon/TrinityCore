--
-- Player bots (local): the class each compiled guide belongs to (roadmap item 250).
--
-- A route a bot cannot execute is time spent standing at givers that will never
-- accept: the compiled data named the guide's *level band* (`bot_guide_map`,
-- from Zygor's own `(<min>-<max>)` label) but carried **no class at all** - the
-- class of a guide lived only inside the licensed guide itself, and
-- `compile_guides.py` drops it (it parses `mapid`, `lfgid`, `next`, the level
-- label and `condition_suggested`'s level band, and nothing else). Every
-- `bot_guide_map` row generated from the compiled guides therefore had
-- `class = 0`, so `BotGuideMgr::CandidateMatchesBot`'s class test never fired
-- and a level-15 Warrior could be handed `...\Warlock\Warlock Intro & Artifacts`
-- (measured live, item 248's session) or `...\Rogue Pickpocketing Quest Line`.
--
-- This table is that missing fact, derived from the guide's *own* metadata by
-- three named markers (the rule is reproduced in
-- `docs/evidence/250-route-class-band/EVIDENCE.md` with the script and its
-- output):
--
--   * `key-segment` - a path segment of the guide key is exactly a class name
--     (`Leveling Guides\Legion (10-70)\Warlock\...`). Zygor files a class-only
--     guide in a folder named after the class; 25 leveling guides, and no
--     non-class guide has such a segment.
--   * `meta` - the guide's `RegisterGuide` metadata gates it on a class itself
--     (`condition_valid=function() return raceclass('DeathKnight') end,
--     condition_valid_msg="Death Knight only."`). The name is taken from the
--     *positive* (not `not raceclass('X')`) form and only when it is a class
--     (a race name - `raceclass('Human')` - is the starter rows' business).
--   * `steps` - every class condition on the guide's own step blocks names the
--     same class and at least half of its step blocks carry one
--     (`Rogue Pickpocketing Quest Line`: 21 of 22 blocks are `|only if Rogue`).
--
-- A guide with none of the three markers keeps **no row here** and stays
-- available to every class - that is deliberate: Zygor's key text alone is not
-- a class signal, and a rule that read it as one would restrict the wrong
-- guides (`...\Garrisons\Garrison Buildings\Large Buildings\Mage Tower`,
-- `...\Garrisons\Tanaan Jungle (6.20) Garrison Campaign\The Warlock`,
-- `...\Followers\Follower Shadow Hunter Rala`, `...\Extra Storylines\The
-- Crimson Rogue`) and would invert `...\Starter Guides\Non-Evoker Dracthyr
-- Starter`. Every row below was checked against its guide's own metadata; the
-- rule's blast radius over the whole client corpus is in the evidence.
--
-- Why a **separate table** and not `bot_guide_map.class`: the band rows are
-- re-derived by `tools/guide-compiler/import-routes.sh` on every client update
-- (`DELETE FROM bot_guide_map WHERE race = 0` then INSERT with `class = 0`), so
-- a class written there is silently lost on the next import. This table is
-- loaded by `BotGuideMgr` alongside the selection rows and is the *only* thing
-- that survives a re-import - the durable home for the derivation is
-- `compile_guides.py`, which a slice cannot edit.
--
-- Scope: the leveling corpus only. That is every guide `bot_guide_map` can
-- select and every target of the 107 `bot_guide_next` chain links (checked: all
-- of them stay under `Leveling Guides\`); a dungeon guide is keyed by instance
-- map and is the same body for every class. The same rule over the other
-- corpora (`Pets & Mounts Guides`, `Achievement Guides`, `Events Guides`,
-- `Title Guides`) names 947 more guides - class mounts, hunter pets, transmog -
-- which no bot route reaches today.
--
-- Applied by the worldserver auto-updater. The data is derived, not hand-kept:
-- re-running the evidence script over a newer client is how the file is
-- regenerated.
--

CREATE TABLE IF NOT EXISTS `bot_guide_class`
(
    `guide`  VARCHAR(255)     NOT NULL,
    `class`  TINYINT UNSIGNED NOT NULL,
    -- Which of the guide's own markers named the class: `key-segment`, `meta`,
    -- `steps`. Kept so a re-derivation can be diffed against this file.
    `source` VARCHAR(16)      NOT NULL,
    PRIMARY KEY (`guide`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

DELETE FROM `bot_guide_class`;

INSERT INTO `bot_guide_class` (`guide`, `class`, `source`) VALUES
('Leveling Guides\\Boosted Characters\\Boosted Character Death Knight Intro', 6, 'meta'),
('Leveling Guides\\Legion (10-70)\\Death Knight\\Death Knight Intro & Artifacts', 6, 'key-segment'),
('Leveling Guides\\Legion (10-70)\\Death Knight\\Death Knight Order Hall Quests', 6, 'key-segment'),
('Leveling Guides\\Starter Guides\\Allied Race Death Knight Starter', 6, 'meta'),
('Leveling Guides\\Starter Guides\\Death Knight Starter', 6, 'meta'),
('Leveling Guides\\Boosted Characters\\Boosted Character Demon Hunter Intro', 12, 'meta'),
('Leveling Guides\\Legion (10-70)\\Demon Hunter\\Demon Hunter Intro & Artifacts', 12, 'key-segment'),
('Leveling Guides\\Legion (10-70)\\Demon Hunter\\Demon Hunter Order Hall Quests', 12, 'key-segment'),
('Leveling Guides\\Starter Guides\\Demon Hunter Starter', 12, 'meta'),
('Leveling Guides\\Boosted Characters\\Boosted Character Druid Intro', 11, 'meta'),
('Leveling Guides\\Legion (10-70)\\Druid\\Druid Intro & Artifacts', 11, 'key-segment'),
('Leveling Guides\\Legion (10-70)\\Druid\\Druid Order Hall Quests', 11, 'key-segment'),
('Leveling Guides\\Dragonflight (10-70)\\Augmentation Questline (Evoker)', 13, 'meta'),
('Leveling Guides\\Legion (10-70)\\Evoker\\Evoker Intro', 13, 'key-segment'),
('Leveling Guides\\Starter Guides\\Dracthyr Starter (10-15)', 13, 'meta'),
('Leveling Guides\\Battle for Azeroth (10-70)\\Hati''s Sacrifice', 3, 'meta'),
('Leveling Guides\\Boosted Characters\\Boosted Character Hunter Intro', 3, 'meta'),
('Leveling Guides\\Legion (10-70)\\Hunter\\Hunter Intro & Artifacts', 3, 'key-segment'),
('Leveling Guides\\Legion (10-70)\\Hunter\\Hunter Order Hall Quests', 3, 'key-segment'),
('Leveling Guides\\Boosted Characters\\Boosted Character Mage Intro', 8, 'meta'),
('Leveling Guides\\Legion (10-70)\\Mage\\Mage Intro & Artifacts', 8, 'key-segment'),
('Leveling Guides\\Legion (10-70)\\Mage\\Mage Order Hall Quests', 8, 'key-segment'),
('Leveling Guides\\Boosted Characters\\Boosted Character Monk Intro', 10, 'meta'),
('Leveling Guides\\Legion (10-70)\\Monk\\Monk Intro & Artifacts', 10, 'key-segment'),
('Leveling Guides\\Legion (10-70)\\Monk\\Monk Order Hall Quests', 10, 'key-segment'),
('Leveling Guides\\Pandaria (10-70)\\Peak of Serenity\\Monk Daily', 10, 'meta'),
('Leveling Guides\\Pandaria (10-70)\\Peak of Serenity\\Monk Daily Quest', 10, 'meta'),
('Leveling Guides\\Pandaria (10-70)\\Peak of Serenity\\Monk Quest 10', 10, 'meta'),
('Leveling Guides\\Pandaria (10-70)\\Peak of Serenity\\Monk Quest 40', 10, 'meta'),
('Leveling Guides\\Pandaria (10-70)\\Peak of Serenity\\Monk Quest 50', 10, 'meta'),
('Leveling Guides\\Pandaria (10-70)\\Peak of Serenity\\Monk Quest 60', 10, 'meta'),
('Leveling Guides\\Pandaria (10-70)\\Peak of Serenity\\Monk Quest 70', 10, 'meta'),
('Leveling Guides\\Pandaria (10-70)\\Peak of Serenity\\Monk Quest 80', 10, 'meta'),
('Leveling Guides\\Pandaria (10-70)\\Peak of Serenity\\Monk Quest 90', 10, 'meta'),
('Leveling Guides\\Pandaria (10-70)\\Peak of Serenity\\Monk Quests', 10, 'meta'),
('Leveling Guides\\Boosted Characters\\Boosted Character Paladin Intro', 2, 'meta'),
('Leveling Guides\\Legion (10-70)\\Paladin\\Paladin Intro & Artifacts', 2, 'key-segment'),
('Leveling Guides\\Legion (10-70)\\Paladin\\Paladin Order Hall Quests', 2, 'key-segment'),
('Leveling Guides\\Battle for Azeroth (10-70)\\Xal''atath''s Gambit - Priest', 5, 'meta'),
('Leveling Guides\\Boosted Characters\\Boosted Character Priest Intro', 5, 'meta'),
('Leveling Guides\\Legion (10-70)\\Priest\\Priest Intro & Artifacts', 5, 'key-segment'),
('Leveling Guides\\Legion (10-70)\\Priest\\Priest Order Hall Quests', 5, 'key-segment'),
('Leveling Guides\\Boosted Characters\\Boosted Character Rogue Intro', 4, 'meta'),
('Leveling Guides\\Legion (10-70)\\Rogue Pickpocketing Quest Line', 4, 'steps'),
('Leveling Guides\\Legion (10-70)\\Rogue\\Rogue Intro & Artifacts', 4, 'key-segment'),
('Leveling Guides\\Legion (10-70)\\Rogue\\Rogue Order Hall Quests', 4, 'key-segment'),
('Leveling Guides\\Boosted Characters\\Boosted Character Shaman Intro', 7, 'meta'),
('Leveling Guides\\Legion (10-70)\\Shaman\\Shaman Intro & Artifacts', 7, 'key-segment'),
('Leveling Guides\\Legion (10-70)\\Shaman\\Shaman Order Hall Quests', 7, 'key-segment'),
('Leveling Guides\\Boosted Characters\\Boosted Character Warlock Intro', 9, 'meta'),
('Leveling Guides\\Dragonflight (10-70)\\Some Wicked Things (Warlock)', 9, 'meta'),
('Leveling Guides\\Legion (10-70)\\Warlock\\Warlock Intro & Artifacts', 9, 'key-segment'),
('Leveling Guides\\Legion (10-70)\\Warlock\\Warlock Order Hall Quests', 9, 'key-segment'),
('Leveling Guides\\Boosted Characters\\Boosted Character Warrior Intro', 1, 'meta'),
('Leveling Guides\\Legion (10-70)\\Warrior\\Warrior Intro & Artifacts', 1, 'key-segment'),
('Leveling Guides\\Legion (10-70)\\Warrior\\Warrior Order Hall Quests', 1, 'key-segment');
