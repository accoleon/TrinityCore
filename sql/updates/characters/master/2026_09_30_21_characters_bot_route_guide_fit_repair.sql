--
-- Player bots (local): drop the persisted guide cursors that are not routes the
-- bot can walk (roadmap item 250).
--
-- `character_bot_route` is a *cursor*: the guide a bot was following and the step
-- it was on, resumed verbatim on the next login (`BotQuestMgr::ResumeRouteCursor`).
-- Until the fit gate existed, the cursor was trusted for its own key alone - a bot
-- that had ever been handed a guide stayed on it for good, so a Warrior logged in
-- still holding `Leveling Guides\Legion (10-70)\Warlock\Warlock Intro & Artifacts`
-- (measured live, item 248's session) walked it to its last step, and a Mage held
-- `...\Rogue Pickpocketing Quest Line`.
--
-- The gate now refuses such a cursor on the next login (BotQuestMgr.cpp: the
-- `GuideFitsBot` check) and re-selects from `bot_guide_map`, but the stale rows
-- are still *written*: nothing but a login rewrites them, and a bot that has not
-- logged in since keeps the wrong guide on disk. This clears exactly those rows,
-- by the same two rules the gate applies:
--
--   * the class of the guide (`bot_guide_class`, derived from the guide's own
--     metadata - see 2026_09_30_20) is not the bot's class;
--   * the bot's level is outside the guide's own band (`bot_guide_map`, from
--     Zygor's `(<min>-<max>)` label, else the band its steps carry).
--
-- Deleting the row is the re-seed: `ResumeRouteCursor` has nothing to resume, so
-- `BotGuideMgr::SelectRoute` picks a route that fits and the controller writes the
-- new cursor on the next save. The abandoned-quest set (`giveups`) is dropped with
-- it, which is right - those give-ups were recorded against a route the bot should
-- never have been walking.
--
-- A cursor that fits is left alone: a fitting row is the whole point of the table,
-- and rewriting it would cost the bot its frontier for nothing.
--

-- The class rule.
DELETE r
  FROM `character_bot_route` AS r
  JOIN `characters`         AS c  ON c.guid = r.guid
  JOIN `bot_guide_class`    AS gc ON gc.guide = r.guide_key
 WHERE gc.class <> 0
   AND gc.class <> c.class;

-- The band rule, against the guide's own selection row.
DELETE r
  FROM `character_bot_route` AS r
  JOIN `characters`         AS c ON c.guid = r.guid
  JOIN `bot_guide_map`      AS m ON m.guide = r.guide_key
 WHERE (m.min_level <> 0 AND c.level < m.min_level)
    OR (m.max_level <> 0 AND c.level > m.max_level);
