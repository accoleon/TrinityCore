--
-- Player bots (local/out-of-tree): the triage ledger's closure proof is durable,
-- and the accept step's two invisible failures get reason keys.
--
-- ===========================================================================
-- 1. `proof`: the closure proof survives a re-arm
-- ===========================================================================
--
-- A triage pass used to record its verdict by appending to `detail`
-- (`SET detail = CONCAT(LEFT(detail, 2500), ' | ', 'CLASSIFIED (item N): ...')`,
-- see dev-tools/quest-ledger/item121-closure.sql). `detail` is not durable:
-- `CHAR_UPS_BOT_PROBLEM` assigns it on every re-arm, so the next live sighting of
-- the row overwrote both the machine context *and* the proof - item 121 found five
-- rows whose item-113 proof had already been destroyed that way, and roadmap item
-- 122 is the fix.
--
-- `proof` is where a verdict now goes. The writer never touches it (the INSERT
-- leaves it at its default, the ON DUPLICATE KEY branch does not assign it), and
-- once a row carries one the writer stops refreshing `detail` too (roadmap item
-- 122's upsert change): a row with a proof is closed evidence, and both halves of
-- what it recorded stay as the pass that closed it left them. `occurrences` and
-- `last_seen` keep counting, so a closed row that comes back is still visible as a
-- regression - which is the half that must not break.
--
-- The convention for a triage pass, then:
--
--   UPDATE bot_problematic_quests
--      SET proof = CONCAT(proof, CASE WHEN proof = '' THEN '' ELSE ' | ' END, 'CLASSIFIED (item N): ...'),
--          Decision = '<decision>', fixed = <0|1>
--    WHERE quest_id = ... AND reason = ... AND race = ... AND `class` = ...;
--
-- and the read side is `.bots problems` (which appends `| PROOF: ...` to the row)
-- or a plain SELECT of `proof`. Rows closed before this update keep their proof in
-- `detail`; migrating them is an operator's call, and the marker differs per item,
-- so it is not done here, e.g.:
--
--   UPDATE bot_problematic_quests
--      SET proof = SUBSTRING(detail, LOCATE(' | CLASSIFIED', detail) + 3)
--    WHERE detail LIKE '% | CLASSIFIED%' AND COALESCE(proof, '') = '';
--
-- The ALTER is guarded so the file is safe to *re-apply*: the auto-updater
-- re-applies any update whose content hash changed, and a bare ADD COLUMN then
-- fails with "Duplicate column name" and takes the whole worldserver down with it.
--
SET @haveProof := (SELECT COUNT(*) FROM `information_schema`.`COLUMNS`
  WHERE `TABLE_SCHEMA` = DATABASE() AND `TABLE_NAME` = 'bot_problematic_quests' AND `COLUMN_NAME` = 'proof');
SET @stmt := IF(@haveProof = 0,
  'ALTER TABLE `bot_problematic_quests` ADD COLUMN `proof` TEXT NULL DEFAULT NULL AFTER `Decision`',
  'SELECT 1');
PREPARE problemProofAlter FROM @stmt;
EXECUTE problemProofAlter;
DEALLOCATE PREPARE problemProofAlter;

-- ===========================================================================
-- 2. Two reason keys for a silently failing accept (BotQuestMgr.cpp)
-- ===========================================================================
--
-- Both are the accept step's version of item 60's `reward_rejected`: the core's
-- accept handler is a chain of silent `return`s
-- (`WorldSession::HandleQuestgiverAcceptQuestOpcode`), so a refused accept used to
-- leave *no* trace anywhere - the step retried until its budget expired, skipped
-- the quest, and the next quest's `prereq_missing` row was the only sign that
-- something behind it had failed (which is exactly how Twilight Highlands' 28597
-- stayed invisible: two spawned givers, no prerequisite, no bot ever accepted it,
-- no ledger row - roadmap item 122's second finding).
--
--   accept_refused     The giver was found, in range, and the bot drove the core's
--                      own accept packet at it; the handler still refused. The
--                      `detail` names the gate through `ExplainAcceptFailure` (the
--                      giver's `creature_queststarter` relation, the interaction
--                      check, `CanTakeQuest`, `CanAddQuest`), plus the guide point.
--                      Recorded once per step entry, so it counts up like any other
--                      defect while the row is open.
--
--   accept_unreached   The accept step spent its whole *travel* budget
--                      (`Bot.Questing.TravelTimeout`) walking to its giver and never
--                      came into range, so the accept never happened at all. The
--                      `detail` names the giver (entry and name), where its nearest
--                      spawn is, how far away it was, whether it has a spawn in the
--                      default phase, and the step's guide point. This is the shape
--                      28597 produced when the route resumed at the step while the
--                      bot stood 7 680 yd away - and the walk it needs used to not
--                      happen at all, because the accept path treated "already in
--                      the giver's phase" as a phase problem and returned without
--                      moving (fixed in the same patch).
--
-- Neither key fires for a *correct* skip: a class/race/level variant advances at
-- the take-quest gate before any giver is resolved, and an already-satisfied step
-- is skipped by `SkipSatisfiedSteps`.
