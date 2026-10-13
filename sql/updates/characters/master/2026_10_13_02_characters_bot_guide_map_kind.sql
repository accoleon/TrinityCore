-- Player bots (item 479): classify every guide selection row as `zone` or `side`.
--
-- A levelling bot must never be handed a Zygor side guide (a daily, blueprint,
-- covenant trial, glyph, tutorial, `(Story Only)` variant): it finishes it in a
-- few steps and parks. `BotGuideMgr::SelectRoute` refuses `side` candidates below
-- the max player level and `BotQuestMgr::ResumeRouteCursor` drops a cursor on one.
--
-- IDEMPOTENT ON PURPOSE: `import-routes.sh` re-derives the generated `bot_guide_map`
-- rows (`..._bot_guide_map_bands.sql`: DELETE race = 0 + INSERT, which gives every
-- new row the column default `zone`), so this file is re-run by the importer right
-- after `bands`. Everything below can run any number of times.
--
-- First match wins:
--   1. the key contains `(Story Only)`                        -> side
--   2. the key is in the hand list (Legion / Shadowlands
--      zones, which carry no `(N-M)` label)                   -> zone
--   3. the last segment ends in a `(N-M)` level label         -> zone
--   4. `\Full Zones (Story + Side Quests)\` or the
--      `Leveling Guides\Starter Guides\` tree                 -> zone
--   5. the key is a source or a target of `bot_guide_next`
--      (a next-chain member; so the `next=` successor path
--      never leaves the zone guides)                          -> zone
--   6. otherwise                                              -> side

SET @bot_guide_map_kind_alter := IF(
  (SELECT COUNT(*) FROM information_schema.columns
    WHERE TABLE_SCHEMA = DATABASE() AND TABLE_NAME = 'bot_guide_map' AND COLUMN_NAME = 'kind') = 0,
  'ALTER TABLE `bot_guide_map` ADD COLUMN `kind` ENUM(''zone'',''side'') NOT NULL DEFAULT ''zone'' AFTER `guide`',
  'DO 0');
PREPARE bot_guide_map_kind_stmt FROM @bot_guide_map_kind_alter;
EXECUTE bot_guide_map_kind_stmt;
DEALLOCATE PREPARE bot_guide_map_kind_stmt;

UPDATE `bot_guide_map` m
   SET m.`kind` = CASE
       WHEN m.`guide` LIKE '%(Story Only)%' THEN 'side'
       WHEN REPLACE(m.`guide`, CHAR(92), '/') IN (
            'Leveling Guides/Legion (10-70)/Legion Intro',
            'Leveling Guides/Legion (10-70)/Azsuna',
            'Leveling Guides/Legion (10-70)/Highmountain',
            'Leveling Guides/Legion (10-70)/Stormheim',
            'Leveling Guides/Legion (10-70)/Suramar',
            'Leveling Guides/Legion (10-70)/Val''sharah',
            'Leveling Guides/Shadowlands (50-70)/Shadowlands Intro & Main Story Questline',
            'Leveling Guides/Shadowlands (50-70)/Bastion',
            'Leveling Guides/Shadowlands (50-70)/Maldraxxus',
            'Leveling Guides/Shadowlands (50-70)/Ardenweald',
            'Leveling Guides/Shadowlands (50-70)/Revendreth',
            'Leveling Guides/Shadowlands (50-70)/The Maw',
            'Leveling Guides/Shadowlands (50-70)/Eternity''s End/Zereth Mortis') THEN 'zone'
       WHEN SUBSTRING_INDEX(m.`guide`, CHAR(92), -1) REGEXP '\\([0-9]+-[0-9]+\\)$' THEN 'zone'
       -- LOCATE, not LIKE: a backslash in a LIKE pattern is the escape character
       WHEN LOCATE(CONCAT(CHAR(92), 'Full Zones (Story + Side Quests)', CHAR(92)), m.`guide`) > 0
         OR LEFT(m.`guide`, 31) = CONCAT('Leveling Guides', CHAR(92), 'Starter Guides', CHAR(92)) THEN 'zone'
       WHEN EXISTS (SELECT 1 FROM `bot_guide_next` n
                     WHERE n.`source` = m.`source` AND (n.`guide` = m.`guide` OR n.`next_guide` = m.`guide`)) THEN 'zone'
       ELSE 'side'
   END;
